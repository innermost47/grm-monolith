// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "core/CoreConstants.hpp"
#include "core/FeelConstants.hpp"
#include "models/AttackTrace.hpp"
#include "models/TransportState.hpp"

namespace instrument
{
	// Live gestures lead. Written attacks give context but never excite another response.
	class AttackField
	{
	public:
		bool enabled() const { return listening.load(); }
		void enable(bool on)
		{
			listening.store(on);
			renew.store(true);
		}

		void begin(const TransportState &transport, double rate)
		{
			if (renew.exchange(false))
				reset();
			active = enabled();
			sampleRate = rate;
			quarter = transport.playing ? transport.ppq : -1.0;
			tempo = transport.playing ? transport.bpm / SECONDS_PER_MINUTE : 0.0;
		}

		void reset()
		{
			for (auto &row : traces)
				for (auto &trace : row)
					trace.start.store(-1.0);
			written.fill({});
			previous.fill({});
			answered.fill(-1.0);
			hand = {};
			samples = 0;
			clock.store(0.0);
		}

		void advance(int count)
		{
			samples += count;
			quarter += count * tempo / sampleRate;
			clock.store(now(), std::memory_order_relaxed);
		}

		void touch(int note, float strength, unsigned tracks, bool midi)
		{
			if (!active || !tracks || note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
				return;
			// A chord (or a key routed to several places) is one impulse.
			if (strength > 0.0f && (hand.start != now() || strength > hand.strength))
				hand = {now(), -1.0, quarter, strength};
			if (!midi)
				return;
			for (std::size_t t = 0; t < traces.size(); ++t)
				if (tracks & (1u << t))
				{
					auto &trace = traces[t][static_cast<std::size_t>(note)];
					++trace.revision;
					if (strength > 0.0f)
					{
						trace.start.store(now());
						trace.quarter.store(quarter);
						trace.strength.store(strength);
						trace.end.store(-1.0);
					}
					else
						trace.end.store(now());
					++trace.revision;
				}
		}

		void release(unsigned tracks)
		{
			for (std::size_t t = 0; t < traces.size(); ++t)
				if (tracks & (1u << t))
					for (auto &trace : traces[t])
						if (trace.end.load() < 0.0)
							trace.end.store(now());
		}

		float attack(int track, float strength)
		{
			if (!active)
				return strength;
			const auto t = static_cast<std::size_t>(track);
			if (written[t].start != now())
			{
				previous[t] = written[t];
				written[t] = {now(), -1.0, quarter, strength};
			}
			else
				written[t].strength = std::max(written[t].strength, strength);

			// Only the next onset on each track. Simultaneous notes keep their balance.
			const double age = now() - hand.start;
			if (age <= 0.0 || age >= feel::RESPONSE || (answered[t] > hand.start && answered[t] != now()))
				return strength;
			answered[t] = now();
			float space = 1.0f;
			for (std::size_t i = 0; i < written.size(); ++i)
				if (i != t)
				{
					const auto &other = written[i].start == now() ? previous[i] : written[i];
					space *= 1.0f - other.strength * remaining(now() - other.start);
				}
			const float depth = feel::SOLO_DEPTH + feel::ENSEMBLE_DEPTH * (1.0f - space);
			return strength * (1.0f - depth * hand.strength * remaining(age));
		}

		double time() const { return clock.load(std::memory_order_relaxed); }
		AttackMoment trace(int track, int note) const
		{
			const auto &slot = traces[static_cast<std::size_t>(track)][static_cast<std::size_t>(note)];
			const auto stamp = slot.revision.load();
			AttackMoment result{slot.start.load(), slot.end.load(), slot.quarter.load(), slot.strength.load()};
			return stamp % 2 || stamp != slot.revision.load() ? AttackMoment{} : result;
		}

	private:
		double now() const { return static_cast<double>(samples) / sampleRate; }
		static float remaining(double age) { return static_cast<float>(std::max(0.0, 1.0 - age / feel::RESPONSE)); }
		std::atomic<bool> listening{true}, renew{true};
		std::atomic<double> clock{0.0};
		std::array<std::array<AttackTrace, MIDI_KEY_COUNT>, SEQ_TRACKS> traces{};
		std::array<AttackMoment, SEQ_TRACKS> written{}, previous{};
		std::array<double, SEQ_TRACKS> answered{};
		AttackMoment hand;
		bool active = false;
		std::int64_t samples = 0;
		double sampleRate = 1.0, quarter = -1.0, tempo = 0.0;
	};
}
