// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include "core/PhraseTrail.h"
#include "core/FeelListener.h"
#include "core/FeelNetwork.h"
#include "core/InputConstants.hpp"
#include "core/InputEar.h"
#include "models/FeelInput.hpp"
#include "models/StereoOutput.hpp"
#include "core/MusicalScales.h"
#include "models/TransportState.hpp"
#include "models/FeelMotion.hpp"

namespace instrument
{
	// Each track listens for itself, or does not. It hears what the hands, the mouse and the inputs do elsewhere, never its own part.
	// Written attacks give context and can move a painted wave. Only live gestures lead the harmony.
	class AttackField
	{
	public:
		static constexpr int ROOM = SEQ_TRACKS; // has no part of its own: it hears everybody
		static constexpr unsigned EVERYONE = (1u << SEQ_TRACKS) - 1u;
		explicit AttackField(const std::atomic<int> *key = nullptr, const std::atomic<int> *mode = nullptr)
			: root(key), scale(mode)
		{
			for (int t = 0; t <= ROOM; ++t)
				listeners[t].sit(t);
		}
		bool enabled() const { return listening.load() != 0; }
		bool hears(int track) const { return track == ROOM ? enabled() : (listening.load() >> track & 1u) != 0; }
		// The tracks that listen, one bit each. One that joins or leaves starts afresh, the others go on.
		void listen(unsigned tracks)
		{
			const auto before = listening.exchange(tracks);
			if ((before == 0) != (tracks == 0))
				renew.store(true);
			changed.fetch_or(before ^ tracks);
		}

		void begin(const TransportState &transport, double rate)
		{
			const bool playing = transport.playing && enabled();
			if (renew.exchange(false) || (active && !playing))
				reset();
			if (const auto moved = changed.exchange(0))
				for (int t = 0; t < SEQ_TRACKS; ++t)
					if ((moved >> t & 1u) != 0)
					{
						listeners[t].reset();
						network.forget(t);
						answered[t] = -1.0;
						if (t < static_cast<int>(dials.size())) // an audio input has no knobs of force
							dials[t].clear();
					}
			active = playing;
			sampleRate = rate;
			for (auto &ear : ears)
				ear.prepare(rate);
			quarter = transport.playing ? transport.ppq : -1.0;
			tempo = transport.playing ? transport.bpm / SECONDS_PER_MINUTE : 0.0;
			response = std::clamp(feel::RESPONSE_BEATS / (tempo > 0.0 ? tempo : 2.0), feel::MIN_RESPONSE, feel::MAX_RESPONSE);
			window = std::max(1, static_cast<int>(std::lround(sampleRate * feel::INPUT_WINDOW)));
		}

		void reset()
		{
			for (auto &dial : dials)
				dial.clear();
			network.reset();
			++revision;
			for (auto &listener : listeners)
				listener.reset();
			for (auto &row : *trails)
				row.clear();
			written.fill({});
			previous.fill({});
			answered.fill(-1.0);
			held = 0;
			samples = measured = 0;
			for (auto &ear : ears)
				ear.reset();
			for (auto &meter : meters)
				meter.store(0.0f, std::memory_order_relaxed);
			for (auto &tint : tints)
				tint.store(0.0f, std::memory_order_relaxed);
			lastInput = -1.0;
			phase = 0.0;
			clock.store(0.0);
			input.store(0.0f);
		}

		void advance(int count)
		{
			samples += count;
			quarter += count * tempo / sampleRate;
			clock.store(now(), std::memory_order_relaxed);
		}

		void calibrate(int strip, FeelInput setting) { settings[strip] = setting; }
		float meter(int strip) const { return meters[strip].load(std::memory_order_relaxed); }
		// From the darkest (-1) to the brightest (1) this input has been.
		float colour(int strip) const { return tints[strip].load(std::memory_order_relaxed); }
		void collect(int strip, const StereoOutput &sound)
		{
			const float left = static_cast<float>(sound.left), right = static_cast<float>(sound.right);
			loudest[strip] = std::max({loudest[strip], std::abs(left), std::abs(right)});
			if (enabled())
				ears[strip].collect(left, right);
		}

		// Keep measuring while stopped. Only a physical rise can start a gesture,
		// so turning up sensitivity on a held note cannot retrigger it.
		void hear(int offset)
		{
			if (active)
				phase += feel::WAVE_RATE;
			if (phase >= sampleRate)
			{
				phase -= sampleRate;
				network.travel(response);
			}
			if (++measured < window)
				return;
			measured = 0;
			HeardMoment heard;
			for (int i = 0; i < input::COUNT; ++i)
			{
				const float peak = std::exchange(loudest[i], 0.0f);
				const float heldPeak = meter(i) * feel::METER_DECAY;
				meters[i].store(std::max(peak, heldPeak < meterFloor ? 0.0f : heldPeak), std::memory_order_relaxed);
				if (!enabled())
					continue;
				// Listening while stopped too: a string already ringing at Play is no new stroke.
				const auto one = ears[i].measure(settings[i]);
				tints[i].store(one.colour, std::memory_order_relaxed);
				if (!active)
					continue;
				heard.level = std::max(heard.level, one.level);
				heard.stroke = std::max(heard.stroke, one.stroke);
				heard.growth = std::max(heard.growth, one.growth);
			}
			if (!active)
				return;
			const double at = now() + offset / sampleRate;
			if (heard.stroke > 0.0f && at - lastInput > feel::INPUT_REST)
			{
				impulse(at, heard.stroke, quarter + offset * tempo / sampleRate);
				lastInput = at;
			}
			else if (heard.growth > 0.0f)
				for (auto &listener : listeners)
					listener.grow(lastInput, heard.growth);
			input.store(heard.level, std::memory_order_relaxed);
		}

		void touch(int note, float strength, unsigned tracks, bool midi, bool pitched = true)
		{
			if (!active || !tracks || note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
				return;
			if (strength > 0.0f)
			{
				impulse(now(), strength, quarter, tracks, pitched ? note : -1);
				if (pitched)
					network.excite(note, strength, now(), tracks);
			}
			if (midi)
			{
				const auto before = held;
				network.hold(note, tracks, pitched && strength > 0.0f, now());
				visit(tracks, [&](PhraseTrail &row)
				{
					if (strength > 0.0f)
						row.press({now(), -1.0, quarter, strength, note});
					else
						row.lift(note, now());
				});
				unwind(before);
			}
		}

		void pedal(unsigned tracks, bool down, bool all = false)
		{
			const auto before = held;
			network.pedal(tracks, down, all, now());
			visit(tracks, [&](PhraseTrail &row) { row.pedal(down, now(), all); });
			if (!all)
				unwind(before);
		}

		void release(unsigned tracks) { pedal(tracks, false, true); }

		template <typename Accept>
		int pitch(int track, int writtenKey, Accept accept)
		{
			if (!active || !hears(track))
				return writtenKey;
			const auto *mode = scale ? &MusicalScales::all()[static_cast<std::size_t>(scale->load())] : nullptr;
			const int tonic = root ? root->load() : 0;
			unsigned playable = 0, degrees = 0;
			for (int k = std::max(MIDI_NOTE_MIN, writtenKey - feel::REACH); k <= std::min(MIDI_NOTE_MAX, writtenKey + feel::REACH); ++k)
			{
				const auto bit = 1u << (k % OCTAVE_SEMITONES);
				if (accept(k))
					playable |= bit;
				if (!mode || mode->has(k - tonic))
					degrees |= bit;
			}
			return network.resolve(track, writtenKey, playable, degrees, now(), response);
		}

		int soundingPitch(int track) const { return network.last(track); }
		double motion(double fraction, int track = ROOM) const
		{
			return hears(track) ? network.membrane(track).motion(track, fraction) : 0.0;
		}

		// A written attack, as it was written: it moves the others, whether its own track listens or not.
		void accent(int track, float strength)
		{
			if (active && strength > 0.0f)
				network.accent(track, strength);
		}

		float attack(int track, float strength)
		{
			if (!active || !hears(track))
				return strength;
			const auto &listener = listeners[track];
			const auto &hand = listener.last();
			const auto t = static_cast<std::size_t>(track);
			if (written[t].start != now())
			{
				previous[t] = written[t];
				written[t] = {now(), -1.0, quarter, strength};
			}
			else
				written[t].strength = std::max(written[t].strength, strength);

			// A single tap answers once. A connected phrase leaves a lighter wake between accents.
			const double age = now() - hand.start;
			if (hand.start < 0.0 || age <= 0.0)
				return strength;
			if (answered[t] == now())
				return std::min(1.0f, strength * ratios[t]);
			const bool first = answered[t] <= hand.start;
			answered[t] = now();
			ratios[t] = 1.0f;
			const float tail = remaining(age);
			const float sustain = listener.holds(held) && age >= feel::HOLD_DELAY ? feel::HOLD * hand.strength : 0.0f;
			const float sound = input.load(std::memory_order_relaxed);
			float pressure = std::max(sustain, sound * feel::CONTINUATION);
			if (first)
			{
				pressure = std::max(pressure, tail * hand.strength);
			}
			else if (listener.connected())
				pressure = std::max(pressure, tail * hand.strength * feel::CONTINUATION);
			if (pressure <= 0.0f)
				return strength;
			float space = 1.0f;
			for (std::size_t i = 0; i < written.size(); ++i)
				if (i != t)
				{
					const auto &other = written[i].start == now() ? previous[i] : written[i];
					space *= 1.0f - other.strength * remaining(now() - other.start);
				}
			const float depth = feel::SOLO_DEPTH + feel::ENSEMBLE_DEPTH * (1.0f - space);
			ratios[t] = 1.0f - depth * std::clamp(pressure, 0.0f, 1.0f);
			if (strength > 0.0f)
			{
				const double contact = listener.connected() || sustain > 0.0f || sound > 0.0f ? pressure : 0.0;
				ratios[t] = network.breathe(track, strength, ratios[t], now(), response, contact) / strength;
			}
			return strength * ratios[t];
		}

		double time() const { return clock.load(std::memory_order_relaxed); }
		bool performing() const { return active; }
		bool sustaining(int track = ROOM) const { return listeners[track].holds(held); }
		// The listening window can only be opened by a live gesture. Written
		// accents can move a curve, never extend the window or start a reply.
		bool present(int track = ROOM) const { return active && hears(track) && listeners[track].present(now(), response, held); }

		double intensity(int track) const
		{
			const auto &listener = listeners[track];
			const double sustain = listener.holds(held) ? listener.last().strength : input.load(std::memory_order_relaxed);
			return network.membrane(track).intensity(track, sustain);
		}

		double influence(int track) const
		{
			const auto &listener = listeners[track];
			return !present(track) ? 0.0 : listener.holds(held) ? 1.0 : remaining(now() - listener.gesture().start);
		}

		// A written part has a resting dynamic of its own. As the hand
		// withdraws it returns to that dynamic, including across loop seams.
		float articulate(int track, float writtenForce)
		{
			if (!active || !hears(track) || writtenForce <= 0.0f)
				return writtenForce;
			const auto &curve = network.membrane(track).curve(track);
			const double pressure = intensity(track);
			const double yield = network.yield();
			const double bend = std::tanh(curve.position[feel::SEGMENTS / 2]);
			const double rest = 1.0 + yield * bend;
			const double level = yield + pressure * (1.0 + yield);
			const double mix = influence(track);
			const double ratio = rest + mix * (level - rest);
			return std::clamp(network.breathe(track, writtenForce,
				static_cast<float>(ratio), now(), response, mix * pressure),
				static_cast<float>(yield) * writtenForce, 1.0f);
		}

		std::array<FeelMotion, NUM_MODULES> dials{};
		void conduct(int track, bool force, bool hardness)
		{
			const auto &curve = network.membrane(track).curve(track);
			const double bend = curve.curvature / (1.0 + curve.curvature);
			// Current touch can pull the voice back even while a previous
			// accent still rings in the sheet. No fixed velocity threshold.
			const double pressure = std::sqrt(listeners[track].last().strength * intensity(track));
			const double pull = influence(track) * (2.0 * pressure - 1.0);
			const double contact = pull * (network.releaseShare() + network.yield() * bend);
			dials[track].aim(force ? pull : 0.0, hardness ? std::clamp(contact, -1.0, 1.0) : 0.0);
		}
		const FeelListener &listener(int track) const { return listeners[track]; }
		std::uint64_t stamp() const { return revision; } // of the last gesture, whoever hears it
		const AttackMoment &gesture() const { return listeners[ROOM].gesture(); }
		const FeelNetwork &relations() const { return network; }
		double memory() const { return response; }
		float energy() const { return input.load(std::memory_order_relaxed); }
		const PhraseTrail &trail(int track) const { return (*trails)[static_cast<std::size_t>(track)]; }
		AttackMoment trace(int track, int note) const { return trail(track).last(note); }

	private:
		// Those for whom the last finger just left.
		void unwind(unsigned before)
		{
			for (int t = 0; t <= ROOM; ++t)
			{
				auto &listener = listeners[t];
				if (!listener.holds(before) || listener.holds(held) || !listener.unwind(now(), response))
					continue;
				++revision;
				if (network.membrane(t).curve(SEQ_TRACKS).slope <= 0.0)
					network.impulse(t, listener.gesture().strength, listener.gesture().key, true);
			}
		}

		// `tracks`: those the gesture plays, none for an audio input.
		void impulse(double at, float strength, double beat, unsigned tracks = 0, int key = -1)
		{
			++revision;
			for (int t = 0; t <= ROOM; ++t)
				if (listeners[t].hears(tracks))
				{
					network.impulse(t, strength, key);
					listeners[t].strike(at, strength, beat, tracks, key);
				}
		}

		template <typename Action>
		void visit(unsigned tracks, Action act)
		{
			for (std::size_t t = 0; t < trails->size(); ++t)
				if (const auto mask = 1u << t; tracks & mask)
				{
					auto &row = (*trails)[t];
					act(row);
					held = row.held() ? held | mask : held & ~mask;
				}
		}

		double now() const { return static_cast<double>(samples) / sampleRate; }
		float remaining(double age) const
		{
			const double x = std::clamp(age / response, 0.0, 1.0);
			return static_cast<float>(1.0 - x * x * x);
		}

		using Trails = std::array<PhraseTrail, SEQ_TRACKS>;
		const std::atomic<int> *root, *scale;
		FeelNetwork network;
		std::unique_ptr<Trails> trails = std::make_unique<Trails>();
		std::atomic<unsigned> listening{EVERYONE}, changed{0};
		std::atomic<bool> renew{true};
		std::atomic<double> clock{0.0};
		std::atomic<float> input{0.0f};
		std::array<AttackMoment, SEQ_TRACKS> written{}, previous{};
		std::array<double, SEQ_TRACKS> answered{};
		std::array<float, SEQ_TRACKS> ratios{};
		std::array<FeelListener, SEQ_TRACKS + 1> listeners{};
		std::uint64_t revision = 0;
		bool active = false;
		unsigned held = 0;
		std::int64_t samples = 0;
		int measured = 0, window = 1;
		std::array<FeelInput, input::COUNT> settings{};
		const float meterFloor = FeelInput::amplitude(feel::MIN_DB);
		std::array<std::atomic<float>, input::COUNT> meters{}, tints{};
		std::array<InputEar, input::COUNT> ears{};
		std::array<float, input::COUNT> loudest{};
		double lastInput = -1.0, response = 1.0;
		double phase = 0.0;
		double sampleRate = 1.0, quarter = -1.0, tempo = 0.0;
	};
}
