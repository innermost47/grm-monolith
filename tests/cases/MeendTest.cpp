// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/MeendTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/Engine.h"
#include "core/KeyboardVoices.h"
#include "core/Meend.h"
#include "core/MeendConstants.hpp"
#include "core/MeendSolver.h"
#include "core/NetworkSolver.h"
#include "core/NoteScaling.h"
#include "core/ParameterRegistry.h"
#include "core/StringSetConstants.hpp"
#include "core/StringSetSolver.h"
#include "core/Tuning.h"
#include "support/AllocationTracker.h"
#include "support/ListeningCopy.h"
#include "support/PitchDetector.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int MAIN = courses::SITAR_COUNT - 1;
		constexpr int NOTE = 60; // fifth parda of the main string, tuned to G3
		constexpr double SECONDS = 1.2, MEASURED_FROM = 0.6;
		constexpr double CENTS_TOLERANCE = 10.0;

		double semitones(double ratio) { return SEMITONES_PER_OCTAVE * std::log2(ratio); }

		// Hooke on two slanted segments, the observed fifth at the easiest parda, and nothing on an open string.
		bool law()
		{
			bool ok = true;
			const double open = StringSetSolver::wire(Sitar, MAIN).hz;
			double largest = 0.0;
			const double force = MeendSolver::fingerForce();
			double previousForce = force;
			for (double width : {0.092, 0.098})
			{
				const double estimate = MeendSolver::requiredForce(width / 2.0);
				std::printf("  %.0f mm centred fret: inferred force %.2f N\n", width * 1000, estimate);
				ok &= estimate > 0.0 && estimate <= previousForce;
				previousForce = estimate;
			}
			for (int parda = 1; parda <= meend::PARDA_COUNT; ++parda)
			{
				double tension = 0.0;
				auto law = MeendSolver::fretted(MAIN, open * std::exp2(parda / SEMITONES_PER_OCTAVE), tension);
				const double small = 1e-4;
				const double hooke = 1.0 + law.stiffness * small * small / 2.0 * (1.0 / law.speaking + 1.0 / law.behind)
					/ (law.speaking + law.behind);
				ok &= std::abs(Meend::tensionRatio(law, small) / hooke - 1.0) < 1e-6 && Meend::pitchRatio(law, 0.0) == 1.0;
				double previous = 1.0;
				for (int step = 1; step <= 10; ++step)
				{
					const double ratio = Meend::pitchRatio(law, meend::PARDA_REACH * step / 10.0);
					ok &= ratio > previous;
					previous = ratio;
				}
				const double pull = std::min(meend::PARDA_REACH, [&]
				{
					double low = 0.0, high = meend::PARDA_REACH;
					for (int i = 0; i < 60; ++i)
						(tension * Meend::fingerForce(law, (low + high) / 2.0) < force ? low : high) = (low + high) / 2.0;
					return low;
				}());
				largest = std::max(largest, Meend::pitchRatio(law, pull));
				if (parda == 1 || parda == 5 || parda == 12 || parda == 20)
					std::printf("  main string, parda %2d: tension %.1f N, EA/T %.0f, parda reach %.1f st, finger reach %.2f st\n",
						parda, tension, law.stiffness, semitones(Meend::pitchRatio(law, meend::PARDA_REACH)), semitones(Meend::pitchRatio(law, pull)));
			}
			std::printf("  finger force %.1f N, largest meend on the main string %.3f semitones\n", force, semitones(largest));
			return ok && std::abs(largest / meend::OBSERVED_RATIO - 1.0) < 1e-6;
		}

		Settings sitar()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_exciter") = ExciterPluck;
			settings.values.at("m1_string_set") = Sitar;
			settings.values.at("m2_geom") = GEOM_OFF;
			return settings;
		}

		// Only a keytracked sitar carries laws; open strings and other sets carry none.
		bool solved()
		{
			auto model = std::make_unique<Model>();
			auto settings = sitar();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto &map = model->noteMaps[0];
			bool ok = map.meend[NoteScaling::wireNote(Tuning::noteFrequency(NOTE))].reach > 0.0;
			for (int key : courses::SITAR_KEYS)
				ok &= map.meend[NoteScaling::wireNote(Tuning::noteFrequency(key))].reach == 0.0;
			for (const auto &law : map.meend)
			{
				ok &= law.reach <= meend::PARDA_REACH && std::isfinite(law.stiffness);
				if (law.reach <= 0.0)
					continue;
				const double top = Meend::pitchRatio(law, law.reach);
				ok &= semitones(top) <= 7.000001;
				for (int step = 1; step <= 8; ++step)
				{
					const double ratio = std::exp2(step / SEMITONES_PER_OCTAVE);
					const double pull = Meend::fractionForRatio(law, ratio);
					ok &= (pull >= 0.0) == (ratio <= top + meend::RATIO_TOLERANCE);
					if (pull >= 0.0)
						ok &= std::abs(Meend::pitchRatio(law, pull * law.reach) - ratio) < 1e-6;
				}
			}
			settings.values.at("m1_string_set") = ClassicalGuitar;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			for (const auto &law : model->noteMaps[0].meend)
				ok &= law.reach == 0.0;
			return ok;
		}

		// Interleaved stereo of one note, the wheel following `wheel` (seconds to a 14-bit value) block by block.
		template <class Wheel>
		std::vector<float> render(const Settings &settings, int note, Wheel wheel, double seconds, std::size_t &allocations,
			float velocity = 0.9f)
		{
			auto model = std::make_unique<Model>();
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return {};
			engine->updateModel(*model);
			engine->reset();
			juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			const auto frames = static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE);
			std::vector<float> out;
			out.reserve((frames + RENDER_BLOCK_SIZE) * RENDER_CHANNELS);
			AllocationTracker::begin();
			engine->setPitchWheel(wheel(0.0)); // set before the note: a descending meend starts pre-pulled
			engine->noteOn(note, velocity);
			while (out.size() < frames * RENDER_CHANNELS)
			{
				engine->setPitchWheel(wheel(static_cast<double>(out.size() / RENDER_CHANNELS) / DEFAULT_SAMPLE_RATE));
				engine->render(block);
				for (int j = 0; j < RENDER_BLOCK_SIZE; ++j)
					for (int channel = 0; channel < RENDER_CHANNELS; ++channel)
						out.push_back(block.getSample(channel, j));
			}
			allocations += AllocationTracker::end();
			return out;
		}

		std::vector<float> render(const Settings &settings, int note, int wheel, std::size_t &allocations)
		{
			return render(settings, note, [wheel](double) { return wheel; }, SECONDS, allocations);
		}

		double played(const Settings &settings, int wheel, std::size_t &allocations)
		{
			const auto out = render(settings, NOTE, wheel, allocations);
			std::vector<double> left;
			for (std::size_t i = static_cast<std::size_t>(MEASURED_FROM * DEFAULT_SAMPLE_RATE) * RENDER_CHANNELS; i < out.size(); i += RENDER_CHANNELS)
				left.push_back(out[i]);
			return left.empty() ? 0.0 : PitchDetector::detect(left, DEFAULT_SAMPLE_RATE, Tuning::noteFrequency(NOTE) * 1.25);
		}

		// Only held keys follow the wheel; a new note starts where the wheel is; a released note keeps its pull,
		// so its release never bends.
		bool heldOnly()
		{
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(sitar(), DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto voices = std::make_unique<KeyboardVoices>();
			const int first = voices->attack(*model, NOTE, 0.9, DEFAULT_SAMPLE_RATE);
			voices->applyMeend(0.5);
			const int second = voices->attack(*model, NOTE + 2, 0.9, DEFAULT_SAMPLE_RATE);
			if (first < 0 || second < 0 || first == second)
				return false;
			auto &a = (*voices)[first];
			auto &b = (*voices)[second];
			b.tick(*model);
			const double base = Tuning::noteFrequency(NOTE + 2);
			const auto &law = model->noteMaps[0].meend[NoteScaling::wireNote(base)];
			const bool started = b.getMeend() == 0.5 &&
				std::abs(b.body(0).playedFrequency() - base * Meend::pitchRatio(law, 0.5 * law.reach)) < 1e-5;
			voices->applyMeend(1.0);
			const bool held = a.getMeend() == 1.0 && b.getMeend() == 1.0;
			a.release();
			voices->applyMeend(0.0);
			const bool released = a.getMeend() == 1.0 && b.getMeend() == 0.0;
			std::printf("  new note starts at the wheel %d, held notes follow %d, released note keeps its pull %d\n", started, held, released);
			return started && held && released;
		}

		bool keyboardTiming()
		{
			auto settings = sitar();
			settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto &map = model->noteMaps[0];
			const auto &law = map.meend[NoteScaling::wireNote(Tuning::noteFrequency(NOTE))];
			const double goal = Meend::fractionForRatio(law, Tuning::noteFrequency(NOTE + 2) / Tuning::noteFrequency(NOTE));
			const double travel = goal * law.reach;
			const auto duration = [&](double distance, double spacing) { return Meend::duration(map.timing, distance, spacing); };
			bool ok = std::abs(Meend::progress(map.timing, 0.5) - 0.5) < 1e-6
				&& std::abs(Meend::progress(map.timing, 1.0) - 1.0) < 1e-6
				&& std::abs(duration(travel, meend::UP_ARRIVAL) - meend::UP_SECONDS) < 1e-5
				&& std::abs(duration(-travel, meend::DOWN_ARRIVAL) - meend::DOWN_SECONDS) < 1e-5
				&& duration(travel, 0.1) < duration(travel, 0.5)
				&& duration(travel / 2, 0.5) < duration(travel, 0.5)
				&& duration(travel, 0.0) > 0.0;
			settings.values.at("m1_meend_auto") = 0.0f;
			settings.values.at("m1_meend_ms") = 320.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto voices = std::make_unique<KeyboardVoices>();
			const int first = voices->attack(*model, NOTE, 0.8, DEFAULT_SAMPLE_RATE);
			if (first < 0)
				return false;
			auto &voice = (*voices)[first];
			auto advance = [&](double seconds)
			{
				for (int n = 0; n < juce::roundToInt(seconds * DEFAULT_SAMPLE_RATE); ++n)
					voice.tick(*model);
				return voice.body(0).meend() / goal;
			};
			advance(0.1);
			voices->attack(*model, NOTE + 2, 0.8, DEFAULT_SAMPLE_RATE);
			const double mid = advance(0.16);
			const double end = advance(0.17);
			voices->releaseKey(*model, NOTE + 2, false, 0.0);
			const double back = advance(0.16);
			std::printf("  manual 320 ms: halfway %.4f, end %.4f, return %.4f\n", mid, end, back);
			return ok && std::abs(mid - 0.5) < 0.02 && std::abs(end - 1.0) < 1e-5
				&& std::abs(back - 0.5) < 0.02 && advance(0.17) == 0.0;
		}

		bool pairedAttack()
		{
			auto settings = sitar();
			settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
			auto model = std::make_unique<Model>();
			auto voices = std::make_unique<KeyboardVoices>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto press = [&](int key) { return voices->attack(*model, key, key == NOTE ? 0.6 : 0.9, DEFAULT_SAMPLE_RATE); };
			const auto lift = [&](int key) { voices->releaseKey(*model, key, false, 0.0); };
			for (bool highFirst : {false, true})
				for (int gap : {0, 48})
				{
					voices->reset();
					const int index = press(highFirst ? NOTE + 7 : NOTE);
					if (index < 0)
						return false;
					auto &v = (*voices)[index];
					for (int j = 0; j < gap; ++j)
						v.tick(*model);
					AllocationTracker::begin();
					press(highFirst ? NOTE : NOTE + 7);
					v.tick(*model);
					bool ok = voices->size() == 1 && v.assignedKey(0) == NOTE + 7 &&
						v.getModuleFrequency(0) == Tuning::noteFrequency(NOTE) && v.body(0).meend() == 1.0;
					for (int j = 0; j < DEFAULT_SAMPLE_RATE / 5; ++j)
						v.tick(*model);
					lift(NOTE + 7);
					for (int j = 0; j < DEFAULT_SAMPLE_RATE / 3; ++j)
						v.tick(*model);
					ok &= v.keyHeld(0) && v.assignedKey(0) == NOTE && v.getAge() > 0.5 && v.body(0).meend() == 0.0;
					lift(NOTE);
					if (AllocationTracker::end() != 0 || !ok || v.keyHeld(0))
						return false;
				}
			voices->reset();
			const int first = press(NOTE);
			press(NOTE + 8);
			if (first < 0 || (*voices)[first].getModuleFrequency(0) != Tuning::noteFrequency(NOTE + 8))
				return false;
			lift(NOTE + 8);
			voices->reset();
			press(NOTE);
			press(45);
			return voices->size() == 2;
		}

		bool chordAttack()
		{
			auto settings = sitar();
			settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
			auto model = std::make_unique<Model>();
			auto voices = std::make_unique<KeyboardVoices>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto press = [&](int offset) { return voices->attack(*model, NOTE + offset, 0.8, DEFAULT_SAMPLE_RATE); };
			const auto lift = [&](int offset) { voices->releaseKey(*model, NOTE + offset, false, 0.0); };
			const auto advance = [&](int samples)
			{
				while (samples-- > 0)
					(*voices)[0].tick(*model);
			};
			const auto at = [&](int offset)
			{
				auto &voice = (*voices)[0];
				return voices->size() == 1 && voice.keyHeld(0) && voice.assignedKey(0) == NOTE + offset &&
					voice.getModuleFrequency(0) == Tuning::noteFrequency(NOTE) &&
					std::abs(voice.body(0).playedFrequency() - Tuning::noteFrequency(NOTE + offset)) < 0.001;
			};
			const int settle = static_cast<int>(DEFAULT_SAMPLE_RATE / 3);
			bool ok = true;
			AllocationTracker::begin();
			int chord[]{0, 4, 7};
			do
			{
				voices->reset();
				press(chord[0]);
				advance(360); // 7.5 ms at 48 kHz
				press(chord[1]);
				advance(360);
				press(chord[2]);
				advance(1);
				ok &= at(7);
				lift(7);
				advance(settle);
				ok &= at(4);
				lift(4);
				advance(settle);
				ok &= at(0) && (*voices)[0].getAge() > 0.65;
				lift(0);
			} while (std::next_permutation(std::begin(chord), std::end(chord)));

			voices->reset();
			for (int offset : {7, 0, 2, 6, 3, 5, 4, 1})
				press(offset);
			advance(1);
			lift(4); // A released intermediate key must be skipped.
			for (int offset : {7, 6, 5, 3, 2, 1, 0})
			{
				ok &= at(offset);
				lift(offset);
				advance(settle);
			}
			ok &= !(*voices)[0].keyHeld(0);
			voices->reset();
			press(0);
			advance(480);
			press(7);
			advance(480); // 20 ms from the first key, 10 ms from the second
			press(4);
			advance(settle);
			ok &= at(4);
			lift(4);
			advance(settle);
			ok &= at(7);
			return AllocationTracker::end() == 0 && ok;
		}

		bool openKrintan()
		{
			auto settings = sitar();
			settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
			auto model = std::make_unique<Model>();
			auto voices = std::make_unique<KeyboardVoices>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const int open = courses::SITAR_KEYS[MAIN];
			const int slot = voices->attack(*model, open, 0.8, DEFAULT_SAMPLE_RATE);
			if (slot < 0)
				return false;
			auto &voice = (*voices)[slot];
			auto ring = [&](int key)
			{
				double energy = 0.0;
				for (int n = 0; n < DEFAULT_SAMPLE_RATE / 10; ++n)
				{
					voice.tick(*model);
					const double sample = voice.getModuleOutput(0);
					energy += sample * sample;
				}
				return energy > 0.0 && std::isfinite(energy) && voice.assignedKey(0) == key &&
					std::abs(voice.body(0).playedFrequency() - Tuning::noteFrequency(key)) < 0.001;
			};
			AllocationTracker::begin();
			bool ok = ring(open);
			for (int key : {60, 67, 63, 60})
			{
				voices->attack(*model, key, 0.7, DEFAULT_SAMPLE_RATE);
				ok &= ring(key);
				voices->releaseKey(*model, key, false, 0.0);
				ok &= ring(open);
			}
			voices->releaseKey(*model, open, false, 0.0);
			return AllocationTracker::end() == 0 && ok && !voice.keyHeld(0) && voice.getAge() > 0.89 && voices->size() == 1;
		}

		bool keyboardPull()
		{
			auto settings = sitar();
			settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
			settings.values.at("m1_tarab_enabled") = 1.0f;
			auto model = std::make_unique<Model>();
			auto voices = std::make_unique<KeyboardVoices>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto press = [&](int key) { return voices->attack(*model, key, 0.8, DEFAULT_SAMPLE_RATE); };
			auto lift = [&](int key) { voices->releaseKey(*model, key, false, 0.0); };
			const int first = press(NOTE);
			if (first < 0)
				return false;
			auto &voice = (*voices)[first];
			const auto settle = [&]
			{
				for (int i = 0; i < DEFAULT_SAMPLE_RATE * 0.4; ++i)
					voice.tick(*model);
			};
			settle();
			AllocationTracker::begin();
			bool ok = press(NOTE + 7) < 0 && voices->size() == 1;
			settle();
			const auto &law = model->noteMaps[0].meend[NoteScaling::wireNote(Tuning::noteFrequency(NOTE))];
			const double interval = semitones(Meend::pitchRatio(law, voice.body(0).meend() * law.reach));
			ok &= std::abs(interval - 7.0) < 0.001 && voice.getAge() > 0.7;
			ok &= voice.body(0).meend() == 1.0;
			press(NOTE + 2);
			settle();
			ok &= std::abs(semitones(Meend::pitchRatio(law, voice.body(0).meend() * law.reach)) - 2.0) < 0.001;
			voices->applyMeend(1.0);
			settle();
			ok &= voice.body(0).meend() == 1.0;
			voices->applyMeend(0.0);
			lift(NOTE + 2);
			settle();
			ok &= voice.assignedKey(0) == NOTE + 7 && voice.body(0).meend() == 1.0;
			const int bass = press(45);
			ok &= bass >= 0 && voices->size() == 2;
			lift(NOTE + 7);
			settle();
			ok &= voice.body(0).meend() == 0.0 && voice.assignedKey(0) == NOTE;
			press(NOTE + 8);
			ok &= voice.getAge() == 0.0 && voice.getModuleFrequency(0) == Tuning::noteFrequency(NOTE + 8);
			lift(NOTE + 8);
			ok &= !voice.keyHeld(0) && bass >= 0 && (*voices)[bass].keyHeld(0);
			lift(NOTE);
			lift(45);
			const auto allocations = AllocationTracker::end();
			std::printf("  keyboard meend +%.4f st, allocations %zu\n", interval, allocations);
			if (!ok || allocations != 0)
				return false;
			voices->reset();
			if (press(NOTE + 4) != first)
				return false;
			settle();
			press(NOTE + 7);
			settle();
			press(NOTE);
			ok &= voice.getAge() == 0.0 && voice.getModuleFrequency(0) == Tuning::noteFrequency(NOTE);
			settle();
			ok &= voice.body(0).meend() == 0.0;
			lift(NOTE);
			settle();
			ok &= !voice.keyHeld(0) && voice.body(0).meend() == 0.0;
			voices->reset();
			settings.values.at("m2_geom") = GEOM_STRING;
			settings.values.at("m2_exciter") = ExciterPluck;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const int shared = press(NOTE);
			const int poly = press(NOTE + 2);
			if (shared < 0 || poly < 0 || shared == poly)
				return false;
			voices->releaseKey(*model, NOTE, true, 1.0);
			auto &owner = (*voices)[shared];
			owner.liftPedal();
			ok &= owner.keyHeld(0) && !owner.holdsModule(1) && !(*voices)[poly].holdsModule(0) && (*voices)[poly].keyHeld(1);
			lift(NOTE + 2);
			return ok && !owner.keyHeld(0) && !(*voices)[poly].keyHeld(1);
		}

		// An open string has no parda to pull: with the tarab ringing, the wheel must change nothing at all,
		// so the sympathetic wires keep their tuning.
		bool tarabUntouched()
		{
			std::size_t allocations = 0;
			auto settings = sitar();
			settings.values.at("m1_tarab_enabled") = 1.0f;
			const int open = courses::SITAR_KEYS[MAIN];
			const auto rest = render(settings, open, meend::WHEEL_CENTRE, allocations);
			const auto top = render(settings, open, meend::WHEEL_TOP, allocations);
			double energy = 0.0;
			bool same = !rest.empty() && rest.size() == top.size();
			for (std::size_t i = 0; same && i < rest.size(); ++i)
			{
				energy += rest[i] * rest[i];
				same = rest[i] == top[i];
			}
			std::printf("  open main string with tarab: identical %d, energy %.3g, allocations %zu\n", same, energy, allocations);
			return same && energy > 0.0 && allocations == 0;
		}

		// The wheel pulls the sitar's played wire to its law, never down, and leaves a guitar alone.
		bool heard()
		{
			std::size_t allocations = 0;
			auto settings = sitar();
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			const auto &law = model->noteMaps[0].meend[NoteScaling::wireNote(Tuning::noteFrequency(NOTE))];
			const double expected = semitones(Meend::pitchRatio(law, law.reach));
			const double rest = played(settings, meend::WHEEL_CENTRE, allocations);
			const double top = played(settings, meend::WHEEL_TOP, allocations);
			const double bottom = played(settings, 0, allocations);
			settings.values.at("m1_string_set") = ClassicalGuitar;
			const double guitar = played(settings, meend::WHEEL_CENTRE, allocations);
			const double guitarTop = played(settings, meend::WHEEL_TOP, allocations);
			const double bent = semitones(top / rest);
			std::printf("  sitar %.2f Hz at rest, %+.3f st pulled (law %+.3f), %+.3f st wheel down; guitar %+.3f st; allocations %zu\n",
				rest, bent, expected, semitones(bottom / rest), semitones(guitarTop / guitar), allocations);
			const auto cents = [](double st) { return std::abs(st) * 100.0; };
			return allocations == 0 && rest > 0.0 && std::abs(expected - 7.0) < 1e-6 && cents(bent - expected) < CENTS_TOLERANCE
				&& cents(semitones(bottom / rest)) < CENTS_TOLERANCE && cents(semitones(guitarTop / guitar)) < CENTS_TOLERANCE;
		}
	}

	namespace
	{
		// A smooth wheel gesture from `from` to `to` between two times (seconds).
		int gesture(double t, double start, double end, int from, int to)
		{
			const double x = std::clamp((t - start) / (end - start), 0.0, 1.0);
			const double eased = x * x * (3.0 - 2.0 * x);
			return static_cast<int>(std::lround(from + eased * (to - from)));
		}

		// Direct engine input keeps the fretted key held with zero pluck force.
		// The current GRM law changes pitch without an independent parda excitation.
		bool silentPull()
		{
			std::size_t allocations = 0;
			const auto audio = render(sitar(), NOTE, [](double t)
			{
				return t < 0.5 ? gesture(t, 0.0, 0.5, meend::WHEEL_CENTRE, meend::WHEEL_TOP)
							   : gesture(t, 0.5, 1.0, meend::WHEEL_TOP, meend::WHEEL_CENTRE);
			}, 1.0, allocations, 0.0f);
			return !audio.empty() && allocations == 0
				&& std::all_of(audio.begin(), audio.end(), [](float sample) { return sample == 0.0f; });
		}

		// Pulled while the string rings, the wire settles on the pitch its law gives; released, it returns.
		bool live(const std::string &wavPath)
		{
			std::size_t allocations = 0;
			auto settings = sitar();
			settings.values.at("m1_tarab_enabled") = 1.0f;
			constexpr double LENGTH = 4.0;
			const auto rising = render(settings, NOTE, [](double t)
			{
				return t < 2.0 ? gesture(t, 0.5, 1.3, meend::WHEEL_CENTRE, meend::WHEEL_TOP)
							   : gesture(t, 2.2, 3.0, meend::WHEEL_TOP, meend::WHEEL_CENTRE);
			}, LENGTH, allocations);
			const auto falling = render(settings, NOTE, [](double t)
			{
				return gesture(t, 0.4, 1.4, meend::WHEEL_TOP, meend::WHEEL_CENTRE);
			}, LENGTH, allocations);
			const auto pitch = [](const std::vector<float> &out, double from, double to, double expected)
			{
				std::vector<double> left;
				for (auto i = static_cast<std::size_t>(from * DEFAULT_SAMPLE_RATE); i < to * DEFAULT_SAMPLE_RATE; ++i)
					left.push_back(out[i * RENDER_CHANNELS]);
				return PitchDetector::detect(left, DEFAULT_SAMPLE_RATE, expected);
			};
			bool finite = !rising.empty() && !falling.empty();
			for (float x : rising)
				finite &= std::isfinite(x);
			const double rest = Tuning::noteFrequency(NOTE);
			const double held = semitones(pitch(rising, 1.5, 2.1, rest * 1.5) / pitch(rising, 0.1, 0.5, rest));
			const double back = semitones(pitch(rising, 3.2, 3.9, rest) / pitch(rising, 0.1, 0.5, rest));
			const double landed = semitones(pitch(falling, 1.8, 2.6, rest) / pitch(rising, 0.1, 0.5, rest));
			const double attack = semitones(pitch(falling, 0.06, 0.35, rest * 1.5) / pitch(rising, 0.06, 0.35, rest));
			std::printf("  pre-pulled attack %+.3f st\n", attack);
			std::printf("  live pull %+.3f st, released %+.3f st, pre-pulled then released %+.3f st, allocations %zu\n",
				held, back, landed, allocations);
			bool ok = finite && allocations == 0 && std::abs(held - 7.0) < 0.1 && std::abs(back) < 0.1 && std::abs(landed) < 0.1;
			ok &= std::abs(attack - meend::MAX_SEMITONES) < 0.1;
			if (!wavPath.empty())
			{
				auto phrase = rising;
				phrase.insert(phrase.end(), falling.begin(), falling.end());
				ok &= ListeningCopy::write(phrase, ListeningCopy::file(wavPath));
			}
			return ok;
		}
	}

	bool MeendTest::run()
	{
		const auto check = [](const char *name, bool ok)
		{
			std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
			return ok;
		};
		return check("Hooke tension, monotonic pull and the observed fifth", law()) &&
			check("Laws on stopped sitar notes only", solved()) &&
			check("Wheel pulls the sitar only, upwards, without allocation", heard()) &&
			check("Open strings and tarab never pulled", tarabUntouched()) &&
			check("Only held notes follow the wheel", heldOnly()) &&
			check("Automatic and manual keyboard meend timing", keyboardTiming()) &&
			check("Pre-pulled keyboard pair in both MIDI orders, return and limits", pairedAttack()) &&
			check("Pre-pulled chord permutations, full reach and fixed onset window", chordAttack()) &&
			check("Open wire krintan over one uninterrupted stroke", openKrintan()) &&
			check("Keyboard meend, return, wire limit and independent polyphonic module", keyboardPull()) &&
			check("No independent parda sound without a pluck", silentPull()) &&
			check("Live and pre-pulled meend, settled and released", live(wavPath));
	}
}
