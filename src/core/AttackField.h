// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include "core/PhraseTrail.h"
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
	// Written attacks give context and can move a painted wave. Only live gestures lead the harmony.
	class AttackField
	{
	public:
		explicit AttackField(const std::atomic<int> *key = nullptr, const std::atomic<int> *mode = nullptr)
			: root(key), scale(mode) {}
		bool enabled() const { return listening.load(); }
		void enable(bool on)
		{
			listening.store(on);
			renew.store(true);
		}

		void begin(const TransportState &transport, double rate)
		{
			const bool playing = transport.playing && enabled();
			if (renew.exchange(false) || (active && !playing))
				reset();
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
			sources = 0;
			call = {};
			chord = 0;
			lettingGo = false;
			for (auto &row : *trails)
				row.clear();
			written.fill({});
			previous.fill({});
			answered.fill(-1.0);
			hand = {};
			following = false;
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
			else if (heard.growth > 0.0f && hand.start == lastInput)
			{
				// The first window caught the foot of the attack. The gesture keeps its date and gains its real strength.
				hand.strength = std::max(hand.strength, heard.growth);
				if (call.start == hand.start)
					call.strength = hand.strength;
			}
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
					network.excite(note, strength, now());
			}
			if (midi)
			{
				const bool wasHeld = held != 0;
				network.hold(note, tracks, pitched && strength > 0.0f, now());
				visit(tracks, [&](PhraseTrail &row)
				{
					if (strength > 0.0f)
						row.press({now(), -1.0, quarter, strength, note});
					else
						row.lift(note, now());
				});
				if (wasHeld && !held)
					unwind();
			}
		}

		void pedal(unsigned tracks, bool down, bool all = false)
		{
			const bool wasHeld = held != 0;
			network.pedal(tracks, down, all, now());
			visit(tracks, [&](PhraseTrail &row) { row.pedal(down, now(), all); });
			if (wasHeld && !held && !all)
				unwind();
		}

		void release(unsigned tracks) { pedal(tracks, false, true); }

		template <typename Accept>
		int pitch(int track, int writtenKey, Accept accept)
		{
			if (!active)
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
		double motion(double fraction, int track = SEQ_TRACKS) const
		{
			return enabled() ? network.membrane().motion(track, fraction) : 0.0;
		}

		float attack(int track, float strength)
		{
			if (!active)
				return strength;
			network.accent(track, strength);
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
			const float sustain = held && age >= feel::HOLD_DELAY ? feel::HOLD * hand.strength : 0.0f;
			const float sound = input.load(std::memory_order_relaxed);
			float pressure = std::max(sustain, sound * feel::CONTINUATION);
			if (first)
			{
				pressure = std::max(pressure, tail * hand.strength);
			}
			else if (following)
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
				const double contact = following || sustain > 0.0f || sound > 0.0f ? pressure : 0.0;
				ratios[t] = network.breathe(track, strength, ratios[t], now(), response, contact) / strength;
			}
			return strength * ratios[t];
		}

		double time() const { return clock.load(std::memory_order_relaxed); }
		bool performing() const { return active; }
		bool sustaining() const { return held != 0; }
		// The listening window can only be opened by a live gesture. Written
		// accents can move a curve, never extend the window or start a reply.
		bool present() const
		{
			return active && hand.start >= 0.0 && (held || now() - call.start < response);
		}

		double intensity(int track) const
		{
			const double sustain = held ? hand.strength : input.load(std::memory_order_relaxed);
			return network.membrane().intensity(track, sustain);
		}

		double influence() const
		{
			return !present() ? 0.0 : held ? 1.0 : remaining(now() - call.start);
		}

		// A written part has a resting dynamic of its own. As the hand
		// withdraws it returns to that dynamic, including across loop seams.
		float articulate(int track, float writtenForce)
		{
			if (!active || writtenForce <= 0.0f)
				return writtenForce;
			const auto &curve = network.membrane().curve(track);
			const double pressure = intensity(track);
			const double yield = network.yield();
			const double bend = std::tanh(curve.position[feel::SEGMENTS / 2]);
			const double rest = 1.0 + yield * bend;
			const double level = yield + pressure * (1.0 + yield);
			const double mix = influence();
			const double ratio = rest + mix * (level - rest);
			const float stroke = std::clamp(network.breathe(track, writtenForce,
				static_cast<float>(ratio), now(), response, mix * pressure),
				static_cast<float>(yield) * writtenForce, 1.0f);
			network.accent(track, stroke);
			return stroke;
		}

		std::array<FeelMotion, NUM_MODULES> dials{};
		void conduct(int track, bool force, bool hardness)
		{
			const auto &curve = network.membrane().curve(track);
			const double bend = curve.curvature / (1.0 + curve.curvature);
			// Current touch can pull the voice back even while a previous
			// accent still rings in the sheet. No fixed velocity threshold.
			const double pressure = std::sqrt(hand.strength * intensity(track));
			const double pull = influence() * (2.0 * pressure - 1.0);
			const double contact = pull * (network.releaseShare() + network.yield() * bend);
			dials[track].aim(force ? pull : 0.0, hardness ? std::clamp(contact, -1.0, 1.0) : 0.0);
		}
		bool resolving() const { return lettingGo; }
		unsigned harmony() const { return chord; }
		std::uint64_t stamp() const { return revision; }
		unsigned players() const { return sources; }
		const AttackMoment &gesture() const { return call; }
		const FeelNetwork &relations() const { return network; }
		double memory() const { return response; }
		float energy() const { return input.load(std::memory_order_relaxed); }
		const PhraseTrail &trail(int track) const { return (*trails)[static_cast<std::size_t>(track)]; }
		AttackMoment trace(int track, int note) const { return trail(track).last(note); }

	private:
		void unwind()
		{
			if (hand.start < 0.0 || now() <= hand.start)
				return;
			const double stored = -std::expm1(-(now() - hand.start) / response);
			call = hand;
			call.start = now();
			call.strength *= static_cast<float>(stored);
			if (network.membrane().curve(SEQ_TRACKS).slope <= 0.0)
				network.impulse(call.strength, hand.key, true);
			lettingGo = true;
			++revision;
		}

		void impulse(double at, float strength, double beat, unsigned tracks = 0, int key = -1)
		{
			++revision;
			network.impulse(strength, key);
			if (hand.start == at)
			{
				sources |= tracks;
				if (key >= 0 && (hand.key < 0 || key < hand.key))
					hand.key = key;
				hand.strength = std::max(hand.strength, strength);
			}
			else
			{
				sources = tracks;
				chord = 0;
				following = hand.start >= 0.0 && at - hand.start < feel::JOIN_GAP;
				hand = {at, -1.0, beat, strength, key};
			}
			call = hand;
			lettingGo = false;
			if (key >= 0)
				chord |= 1u << (key % OCTAVE_SEMITONES);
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
		std::atomic<bool> listening{true}, renew{true};
		std::atomic<double> clock{0.0};
		std::atomic<float> input{0.0f};
		std::array<AttackMoment, SEQ_TRACKS> written{}, previous{};
		std::array<double, SEQ_TRACKS> answered{};
		std::array<float, SEQ_TRACKS> ratios{};
		AttackMoment hand, call;
		unsigned chord = 0;
		bool lettingGo = false;
		std::uint64_t revision = 0;
		unsigned sources = 0;
		bool active = false, following = false;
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
