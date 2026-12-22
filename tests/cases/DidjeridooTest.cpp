// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/DidjeridooTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <juce_core/juce_core.h>
#include "core/MouthConstants.hpp"
#include "core/PresetState.h"
#include "core/Tuning.h"
#include "core/player/Mouth.h"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "models/MouthGesture.hpp"
#include "support/BandEnergy.h"
#include "support/OfflineRenderer.h"
#include "support/PitchDetector.h"
#include "support/PresetSound.h"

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
			const auto share = [](const Take &t, double from, double to) { return t.band(0.8, 1.6, from, to) - t.level(0.8, 1.6); };
			const double bright = share(b, 1600.0, 4000.0) - share(a, 1600.0, 4000.0), deep = share(b, 40.0, 400.0) - share(a, 40.0, 400.0);
			bool ok = expect(bright > 8.0 && deep < -5.0, "a tongue raised to the front: %.1f dB from 1.6 to 4 kHz, %.1f dB under 400 Hz", bright, deep);
			auto moved = mouth(open);
			std::vector<ScenarioEvent> events = {ScenarioEvent::noteOn(0.0, DEEP, 0.72f)};
			for (const auto &[id, value] : mouth(high))
				events.push_back(ScenarioEvent::parameterChange(0.8, id, value));
			const auto c = play(moved, events, 1.6).get();
			const double before = c.band(0.4, 0.8, 1600.0, 4000.0) - c.level(0.4, 0.8), after = c.band(1.1, 1.6, 1600.0, 4000.0) - c.level(1.1, 1.6);
			return expect(after - before > 8.0, "and while the note sounds: %.1f dB", after - before) && ok;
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
				const double drone = t.level(0.4, 0.8), hush = t.level(0.94, 1.0) - drone, burst = t.level(1.0, 1.08) - drone;
				const double puff = t.band(1.0, 1.08, 600.0, 5000.0) - t.band(0.4, 0.8, 600.0, 5000.0);
				ok &= expect(hush < -12.0 && burst > 8.0 && puff > 18.0, "a P: %.1f dB while shut, %.1f dB as it bursts, %.1f dB of puff", hush, burst, puff);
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
			ok &= expect(cry > 12.0 && top > 3.0 && std::abs(after) < 3.0, "a howl: %.1f dB over the drone from 300 to 1600 Hz, %.1f dB at its top note, the drone after it %.1f dB", cry, top, after);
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
		const bool ok = drones() & mouthIsHeard() & toots() & turns() & bursts() & calls() & cheeks() & oldSounds();
		std::printf("--- %s: %s\n", name(), ok ? "PASSED" : "FAILED");
		return ok;
	}
}
