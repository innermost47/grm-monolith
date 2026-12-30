// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/LinkClock.h"
#include <ableton/Link.hpp>
#include <ableton/link/HostTimeFilter.hpp>
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		using Micros = std::chrono::microseconds;
		constexpr double MICROS = 1.0e6;
		constexpr double CORRECTION_SECONDS = 0.08, MAX_TRIM = 0.05;

		// Keep the sequencer within its playable range, including the spacing of its bars.
		double ratio(double bpm)
		{
			double scale = 1.0;
			while (bpm * scale > SEQ_MAX_BPM)
				scale *= 0.5;
			return scale;
		}
	}

	class AbletonClock final : public LinkClock
	{
	public:
		void enable(bool on, double bpm, bool playing) override
		{
			if (enabled() == on)
				return;
			if (on)
			{
				// Seed a new local timeline before discovery. Joining an existing session must
				// never send the project's tempo or a start/stop command to its participants.
				setTempo(bpm);
				initialPlay.store(playing);
				++generation;
			}
			link.enable(on);
			waiting.store(false);
		}

		bool enabled() const override { return link.isEnabled(); }
		int peers() const override { return enabled() ? static_cast<int>(link.numPeers()) : 0; }
		void syncTransport(bool on) override { link.enableStartStopSync(on); }
		bool syncTransport() const override { return link.isStartStopSyncEnabled(); }

		double tempo() const override
		{
			const double bpm = link.captureAppSessionState().tempo();
			return bpm * ratio(bpm);
		}

		void setTempo(double bpm) override
		{
			auto session = link.captureAppSessionState();
			session.setTempo(bpm, link.clock().micros());
			link.commitAppSessionState(session);
		}

		void reset() override
		{
			filter.reset();
			sample = 0.0;
			playing = launching = false;
			waiting.store(false);
		}

		void advance(TransportState &block, std::atomic<bool> &request, double rate, int samples) override
		{
			const auto revision = generation.load();
			const bool joining = seen != revision;
			if (joining)
			{
				seen = revision;
				reset();
				playing = initialPlay.load();
			}
			const auto time = filter.sampleTimeToHostTime(sample) + Micros(std::llround(latencySamples.load() * MICROS / rate));
			sample += samples;
			auto session = link.captureAudioSessionState();
			const double scale = ratio(session.tempo());
			const double quantum = block.grid.barQuarters() / scale;
			block.bpm = session.tempo() * scale;

			// A local gesture wins over a simultaneous remote command. Merely switching on
			// Start Stop Sync does not replay a transport state from a previous connection.
			const bool local = block.playing != playing;
			const bool remote = !joining && syncTransport() && session.timeForIsPlaying() != lastCommand && session.isPlaying() != playing;
			if (local)
				session.setIsPlaying(block.playing, time);
			else if (remote)
			{
				bool expected = playing;
				block.playing = session.isPlaying();
				request.compare_exchange_strong(expected, block.playing);
			}
			lastCommand = session.timeForIsPlaying();

			const bool starting = !playing && block.playing;
			if (starting)
			{
				session.requestBeatAtStartPlayingTime(0.0, quantum);
				launching = true;
			}
			else if (joining && playing && !local)
				session.requestBeatAtTime(block.ppq / scale, time, quantum);
			if (local || starting || (joining && playing))
				link.commitAudioSessionState(session);
			playing = block.playing;
			if (!playing)
			{
				launching = false;
				waiting.store(false);
				block.ppq = 0.0;
				return;
			}

			const double beat = session.beatAtTime(time, quantum) * scale;
			const double perSample = block.bpm / (SECONDS_PER_MINUTE * rate);
			if (launching)
			{
				// Let the existing scheduler place step zero within the crossing block.
				block.playing = beat + (samples - 0.5) * perSample > 0.0;
				block.ppq = block.playing ? std::min(0.0, beat) : 0.0;
				launching = !block.playing;
			}
			else
			{
				// Keep sample positions contiguous despite driver jitter and oscillator drift.
				// Only a new session with a different phase calls for a relocation.
				const double error = std::remainder(beat - block.ppq, block.grid.barQuarters());
				if (std::abs(error) > block.grid.quarters() * 0.5)
				{
					block.ppq += error;
					if (block.ppq < 0.0)
						block.ppq += block.grid.barQuarters();
				}
				else
				{
					const double trim = block.bpm * MAX_TRIM;
					block.bpm += std::clamp(error * SECONDS_PER_MINUTE / CORRECTION_SECONDS, -trim, trim);
				}
			}
			waiting.store(launching);
		}

	private:
		ableton::Link link{120.0};
		ableton::link::HostTimeFilter<ableton::Link::Clock> filter;
		std::atomic<unsigned> generation{0};
		std::atomic<bool> initialPlay{false};
		unsigned seen = 0;
		Micros lastCommand{};
		double sample = 0.0;
		bool playing = false, launching = false;
	};

	std::unique_ptr<LinkClock> LinkClock::create() { return std::make_unique<AbletonClock>(); }
}
