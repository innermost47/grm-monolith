// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/DidjeridooTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <array>
#include <future>
#include <juce_core/juce_core.h>
#include "core/winds/MouthConstants.hpp"
#include "core/projects/PresetState.h"
#include "core/tuning/Tuning.h"
#include "core/player/Mouth.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/winds/MouthGesture.hpp"
#include "support/measure/BandEnergy.h"
#include "support/render/OfflineRenderer.h"
#include "support/measure/PitchDetector.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int DEEP = 36; // C2, near the bore of the factory instrument
		using Knobs = std::vector<std::pair<std::string, float>>;

		struct Take
		{
			std::vector<float> out;
			double rate = DEFAULT_SAMPLE_RATE;
			double band(double from, double to, double low, double high) const { return BandEnergy::spectrumDb(out, rate, from, to - from, low, high); }
			double level(double from, double to) const { return band(from, to, 20.0, 16000.0); }
			// Of a note, against the partial of another one: which of the two registers sounds.
			double near(double from, double to, double hz) const { return band(from, to, 0.96 * hz, 1.04 * hz); }
			double cents(double from, double to, double hz) const
			{
				std::vector<double> mono;
				for (auto i = static_cast<std::size_t>(from * rate); i < static_cast<std::size_t>(to * rate); ++i)
					mono.push_back(out[2 * i]);
				// Bright partials can hide the period: only the lowest ones tell it.
				const double follow = 1.0 - std::exp(-2.0 * PI * hz / rate);
				for (int pass = 0; pass < 3; ++pass)
				{
					double low = 0.0;
					for (auto &x : mono)
						x = low += follow * (x - low);
				}
				return CENTS_PER_OCTAVE * std::log2(PitchDetector::detect(mono, rate, hz) / hz);
			}
		};

		Knobs mouth(const MouthGesture &gesture)
		{
			auto held = gesture;
			Knobs knobs;
			for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
				knobs.emplace_back(std::string("m1_") + mouth::of(t).id, static_cast<float>(*held.organ(t)));
			return knobs;
		}

		// The factory instrument, its LFOs stopped.
		std::future<Take> play(const Knobs &knobs, std::vector<ScenarioEvent> events, double seconds, double rate = DEFAULT_SAMPLE_RATE)
		{
			RenderScenario s;
			s.sampleRate = rate;
			s.durationSeconds = seconds;
			s.parameterOverrides = PresetSound::load("Didgeridoo");
			for (const char *lfo : {"", "2_", "3_", "4_", "5_"})
				s.parameterOverrides.emplace_back(std::string("m1_") + lfo + "lfo_depth", 0.0f);
			s.parameterOverrides.insert(s.parameterOverrides.end(), knobs.begin(), knobs.end());
			s.events = std::move(events);
			return std::async(std::launch::async, [s] { return Take{OfflineRenderer().render(s), s.sampleRate}; });
		}

		bool expect(bool right, const char *format, double a = 0.0, double b = 0.0, double c = 0.0)
		{
			std::printf("    [%s] ", right ? "ok" : "FAIL");
			std::printf(format, a, b, c);
			std::printf("\n");
			return right;
		}

		bool drones()
		{
			bool ok = true;
			std::vector<std::pair<int, std::future<Take>>> takes;
			for (int key : {28, DEEP, 38, 43, 50, 60})
				takes.emplace_back(key, play({}, {ScenarioEvent::noteOn(0.0, key, 0.72f)}, 1.6));
			for (auto &[key, take] : takes)
			{
				const auto t = take.get();
				const double cents = t.cents(0.8, 1.6, Tuning::noteFrequency(key));
				ok &= expect(std::abs(cents) < 35.0 && t.level(0.8, 1.6) > -45.0, "key %.0f drones %.0f cents from its note", key, cents);
			}
			auto soft = play({}, {ScenarioEvent::noteOn(0.0, DEEP, 0.1f)}, 1.6), loud = play({}, {ScenarioEvent::noteOn(0.0, DEEP, 1.0f)}, 1.6);
			const auto a = soft.get(), b = loud.get();
			ok &= expect(b.level(0.8, 1.6) > a.level(0.8, 1.6) + 2.0, "a stronger breath is louder, by %.1f dB", b.level(0.8, 1.6) - a.level(0.8, 1.6));
			// Nothing stops the sound short: the bore, the lips and the bell alone carry it up.
			ok &= expect(b.band(0.8, 1.6, 6400.0, 16000.0) - b.level(0.8, 1.6) > -45.0, "highs above 6.4 kHz %.1f dB of the whole", b.band(0.8, 1.6, 6400.0, 16000.0) - b.level(0.8, 1.6));
			for (double rate : {44100.0, 96000.0})
			{
				const auto t = play({}, {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.6, rate).get();
				ok &= expect(std::abs(t.cents(0.8, 1.6, Tuning::noteFrequency(DEEP))) < 45.0, "at %.0f Hz too", rate);
			}
			return ok;
		}

		// Tarnopolsky et al., JASA 119, 2006: a tongue near the palate sends bands of the drone out and holds others back.
		bool mouthIsHeard()
		{
			MouthGesture open, high;
			high.jaw = 0.1;
			high.tongue = 0.9;
			high.height = 1.0;
			auto low = play(mouth(open), {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.6), front = play(mouth(high), {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.6);
			const auto a = low.get(), b = front.get();
			const auto share = [](const Take &t) { return t.band(0.8, 1.6, 1600.0, 4000.0) - t.level(0.8, 1.6); };
			bool ok = expect(share(b) - share(a) > 8.0, "a tongue raised to the front: %.1f dB from 1.6 to 4 kHz", share(b) - share(a));
			auto moved = mouth(open);
			std::vector<ScenarioEvent> events = {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)};
			for (const auto &[id, value] : mouth(high))
				events.push_back(ScenarioEvent::parameterChange(0.8, id, value));
			const auto c = play(moved, events, 1.6).get();
			const double before = c.band(0.4, 0.8, 1600.0, 4000.0) - c.level(0.4, 0.8), after = c.band(1.1, 1.6, 1600.0, 4000.0) - c.level(1.1, 1.6);
			return expect(after - before > 8.0, "and while the note sounds: %.1f dB", after - before) && ok;
		}

		using Timbre = std::array<double, 11>;

		// Third octaves from 315 Hz to 3150 Hz, where a mouth shapes the drone, over their whole.
		Timbre timbre(const Take &t)
		{
			Timbre bands;
			for (std::size_t i = 0; i < bands.size(); ++i)
			{
				const double middle = 315.0 * std::exp2(i / 3.0);
				bands[i] = t.band(0.7, 1.4, middle * std::exp2(-1.0 / 6.0), middle * std::exp2(1.0 / 6.0)) - t.band(0.7, 1.4, 200.0, 4000.0);
			}
			return bands;
		}

		double apart(const Timbre &a, const Timbre &b)
		{
			double sum = 0.0;
			for (std::size_t i = 0; i < a.size(); ++i)
				sum += (a[i] - b[i]) * (a[i] - b[i]);
			return std::sqrt(sum / static_cast<double>(a.size()));
		}

		// The drone stays on the first resonance of the bore: no other partial takes its place.
		bool holds(const Take &t, int key)
		{
			const double note = Tuning::noteFrequency(key);
			double others = -200.0;
			for (int n = 2; n < 5; ++n)
				others = std::max(others, t.near(0.7, 1.4, n * note));
			return t.near(0.7, 1.4, note) > others - 8.0 && std::abs(t.cents(0.7, 1.4, note)) < 45.0;
		}

		// Two extremes hid it once: a knob is heard at every quarter of its travel, and never lets the drone go.
		bool everyOrganIsHeard()
		{
			bool ok = true;
			for (int target : {LfoJaw, LfoTongue, LfoTongueHeight, LfoLips})
			{
				std::vector<std::future<Take>> takes;
				for (int quarter = 0; quarter < 5; ++quarter)
					takes.push_back(play({{std::string("m1_") + mouth::of(target).id, 0.25f * quarter}}, {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.4));
				std::vector<Timbre> heard;
				bool held = true;
				for (auto &take : takes)
				{
					const auto t = take.get();
					heard.push_back(timbre(t));
					held &= holds(t, DEEP);
				}
				double least = 100.0;
				for (std::size_t i = 1; i < heard.size(); ++i)
					least = std::min(least, apart(heard[i], heard[i - 1]));
				std::printf("    %s%s\n", mouth::of(target).id, held ? "" : " lets the drone go");
				ok &= expect(held && least > 1.0 && apart(heard.front(), heard.back()) > 4.5, "turned: %.1f dB at least over a quarter, %.1f dB from end to end", least,
					apart(heard.front(), heard.back()));
			}
			return ok;
		}

		bool anyMouthDrones()
		{
			const MouthGesture mouths[] = {{0.0, 0.6, 0.8, 0.8, 0.58, 0.0}, {0.5, 0.6, 0.8, 0.8, 0.58, 0.0}, {1.0, 0.6, 0.8, 0.8, 0.58, 0.0}, {0.2, 0.0, 0.8, 0.8, 0.58, 0.0},
				{0.2, 1.0, 0.8, 0.8, 0.58, 0.0}, {0.9, 0.2, 0.3, 1.0, 0.58, 0.0}, {0.05, 0.8, 0.9, 0.7, 0.58, 0.0}, {0.2, 0.5, 0.85, 0.18, 0.58, 0.0}};
			bool ok = true;
			for (int key : {31, 43, 57})
			{
				std::vector<std::future<Take>> takes;
				for (float breath : {0.25f, 1.0f})
					for (const auto &m : mouths)
						takes.push_back(play(mouth(m), {ScenarioEvent::noteOn(0.0, key, breath)}, 1.4));
				int gone = 0;
				for (auto &take : takes)
					gone += !holds(take.get(), key);
				ok &= expect(gone == 0, "key %.0f: %.0f mouths of %.0f let the drone go", key, gone, static_cast<double>(takes.size()));
			}
			return ok;
		}

		bool toots()
		{
			bool ok = true;
			std::vector<std::future<Take>> takes;
			const MouthGesture mouths[] = {{}, {0.1, 0.9, 1.0, 0.8, 0.5, 0.0}, {0.1, 0.55, 1.0, 0.8, 0.5, 0.0}, {0.2, 0.15, 0.9, 0.8, 0.5, 0.0}, {0.8, 0.5, 0.2, 0.8, 0.5, 0.0}};
			for (const auto &m : mouths)
				takes.push_back(play(mouth(m), {ScenarioEvent::noteOn(0.0, DEEP, 0.72f), ScenarioEvent::parameterChange(0.8, "m1_lip_toot", 1.0f),
					ScenarioEvent::parameterChange(1.6, "m1_lip_toot", 0.0f)}, 2.4));
			const double drone = Tuning::noteFrequency(DEEP), over = 3.06 * drone;
			int k = 0;
			for (auto &take : takes)
			{
				const auto t = take.get();
				const auto under = [&](double from, double to) { return std::max(t.near(from, to, drone), t.near(from, to, 2.0 * drone)) - t.near(from, to, over); };
				ok &= expect(under(0.4, 0.8) > -12.0 && under(1.2, 1.6) < -15.0 && under(2.0, 2.4) > -12.0,
					"mouth %.0f: the drone is %.0f dB under the toot, and comes back", ++k, -under(1.2, 1.6));
			}
			return ok;
		}

		// Knobs of the bore turned in half a second: no crackle, which is heard far above the partials of a deep drone.
		bool turns()
		{
			struct Turn { const char *id; float from, to; };
			std::vector<std::pair<Turn, std::future<Take>>> takes;
			for (const Turn turn : {Turn{"m1_size", 1.5f, 0.5f}, Turn{"m1_size", 1.0f, 2.0f}, Turn{"m1_thickness", 0.02f, 0.03f}, Turn{"m1_pos", 0.2f, 0.4f}})
			{
				std::vector<ScenarioEvent> events = {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)};
				for (int i = 0; i <= 50; ++i)
					events.push_back(ScenarioEvent::parameterChange(0.8 + 0.01 * i, turn.id, turn.from + (turn.to - turn.from) * i / 50.0f));
				takes.emplace_back(turn, play({{turn.id, turn.from}}, events, 1.8));
			}
			bool ok = true;
			for (auto &[turn, take] : takes)
			{
				const auto t = take.get();
				const auto hiss = [&](double from, double to) { return t.band(from, to, 6000.0, 16000.0) - t.level(from, to); };
				const double over = hiss(0.8, 1.3) - std::max(hiss(0.4, 0.8), hiss(1.4, 1.8));
				std::printf("    %s from %.2f to %.2f\n", turn.id, turn.from, turn.to);
				ok &= expect(over < 4.0, "turned while it sounds: highs %.1f dB over the still drone", over);
			}
			return ok;
		}

		// Lips shut in the middle of a drone, then let go: silence, a burst, the drone again.
		bool bursts()
		{
			bool ok = true;
			std::vector<std::pair<int, std::future<Take>>> takes;
			for (int key : {31, DEEP, 43, 50})
				takes.emplace_back(key, play({}, {ScenarioEvent::noteOn(0.0, key, 0.72f), ScenarioEvent::parameterChange(0.8, "m1_lip_shut", 1.0f),
					ScenarioEvent::parameterChange(1.0, "m1_lip_shut", 0.0f)}, 2.0));
			for (auto &[key, take] : takes)
			{
				const auto t = take.get();
				// The drone holds a good part of its own sound where the puff is.
				const double drone = t.level(0.4, 0.8), hush = t.level(0.94, 1.0) - drone, burst = t.level(1.0, 1.08) - drone;
				const double puff = t.band(1.0, 1.08, 600.0, 5000.0) - t.band(0.4, 0.8, 600.0, 5000.0);
				ok &= expect(hush < -12.0 && burst > 8.0 && puff > 12.0, "a P: %.1f dB while shut, %.1f dB as it bursts, %.1f dB of puff", hush, burst, puff);
				const double cents = t.cents(1.4, 2.0, Tuning::noteFrequency(key));
				ok &= expect(std::abs(cents) < 35.0 && std::abs(t.level(1.6, 2.0) - drone) < 3.0, "key %.0f: the drone comes back %.0f cents from its note", key, cents);
			}
			return ok;
		}

		bool calls()
		{
			// A fifth above, a voice makes the drone beat an octave below: sounds appear halfway between its partials.
			const Knobs quiet = {{"m1_lip_interval", 7.02f}};
			auto sung = quiet;
			sung.emplace_back("m1_lip_call", 1.0f);
			auto a = play(quiet, {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.8), b = play(sung, {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)}, 1.8);
			const auto drone = a.get(), call = b.get();
			const auto between = [](const Take &t)
			{
				double sum = 0.0;
				for (int n = 3; n < 9; ++n)
					sum += std::pow(10.0, 0.1 * t.near(0.9, 1.8, (n + 0.5) * Tuning::noteFrequency(DEEP)));
				return 10.0 * std::log10(sum) - t.level(0.9, 1.8);
			};
			const double rough = between(call) - between(drone), louder = call.band(0.9, 1.8, 300.0, 4000.0) - drone.band(0.9, 1.8, 300.0, 4000.0);
			bool ok = expect(rough > 10.0 && louder > 3.0, "a shout over the drone: %.1f dB between its partials, %.1f dB louder from 300 Hz to 4 kHz", rough, louder);
			// A dingo howls: far above the drone, up and down again.
			std::vector<ScenarioEvent> events = {ScenarioEvent::noteOn(0.0, DEEP, 0.72f), ScenarioEvent::parameterChange(0.8, "m1_lip_call", 1.0f)};
			for (int i = 0; i <= 40; ++i)
				events.push_back(ScenarioEvent::parameterChange(0.8 + 0.02 * i, "m1_lip_interval", static_cast<float>(28.0 + 14.0 * std::sin(PI * i / 40.0))));
			events.push_back(ScenarioEvent::parameterChange(1.65, "m1_lip_call", 0.0f));
			const auto howl = play({{"m1_lip_interval", 28.0f}}, events, 2.5).get();
			const double cry = howl.band(0.9, 1.6, 300.0, 1600.0) - howl.band(0.4, 0.8, 300.0, 1600.0), after = howl.level(2.0, 2.5) - howl.level(0.4, 0.8);
			const double top = howl.band(1.15, 1.25, 640.0, 820.0) - howl.band(1.15, 1.25, 300.0, 580.0);
			ok &= expect(cry > 10.0 && top > 3.0 && std::abs(after) < 3.0, "a howl: %.1f dB over the drone from 300 to 1600 Hz, %.1f dB at its top note, the drone after it %.1f dB", cry, top, after);
			return ok;
		}

		bool cheeks()
		{
			const auto t = play({}, {ScenarioEvent::noteOn(0.0, DEEP, 0.72f), ScenarioEvent::parameterChange(0.8, "m1_lip_nose", 1.0f),
				ScenarioEvent::parameterChange(1.1, "m1_lip_nose", 0.0f)}, 2.4).get();
			const double fall = t.level(0.4, 0.8) - t.level(0.9, 1.1), back = t.level(2.0, 2.4) - t.level(0.4, 0.8);
			return expect(fall < 12.0 && std::abs(back) < 3.0, "the cheeks hold the drone over a breath, %.1f dB lower", fall);
		}

		bool oldSounds()
		{
			juce::XmlElement sound("PARAMS");
			const auto set = [&sound](const juce::String &id, double value)
			{
				auto *param = sound.createNewChildElement(APVTS_PARAM_TAG);
				param->setAttribute(APVTS_PARAM_ID, "m1_" + id);
				param->setAttribute(APVTS_PARAM_VALUE, value);
			};
			const auto get = [&sound](const juce::String &id) { return sound.getChildByAttribute(APVTS_PARAM_ID, "m1_" + id)->getDoubleAttribute(APVTS_PARAM_VALUE); };
			set("geom", GEOM_CLOSED_TUBE);
			set("exciter", ExciterLips);
			set("voice_overtone", 8.0);
			set(LIPS_MOUTH_ID, 0.5);
			set(LIPS_VOWEL_ID, 0.75);
			set("lfo_target", LfoVowel);
			set("lfo_depth", 1.0);
			set("2_lfo_target", LfoMouth);
			PresetState::upgrade(sound);
			auto place = Mouth::vowel(0.75);
			bool same = true;
			for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
				same &= std::abs(get(mouth::of(t).id) - *place.organ(t)) < 1e-6;
			return expect(same && mouth::isOrgan(static_cast<int>(get("lfo_target"))) && get("2_lfo_target") == LfoJaw,
				"an old sound's vowel places the organs, its LFOs move them");
		}
	}

	bool DidjeridooTest::run()
	{
		std::printf("--- %s ---\n", name());
		const bool ok = drones() & mouthIsHeard() & everyOrganIsHeard() & anyMouthDrones() & toots() & turns() & bursts() & calls() & cheeks() & oldSounds();
		std::printf("--- %s: %s\n", name(), ok ? "PASSED" : "FAILED");
		return ok;
	}
}
