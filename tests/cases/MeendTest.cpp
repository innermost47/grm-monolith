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
				ok &= law.reach <= meend::PARDA_REACH && std::isfinite(law.stiffness);
			settings.values.at("m1_string_set") = ClassicalGuitar;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			for (const auto &law : model->noteMaps[0].meend)
				ok &= law.reach == 0.0;
			return ok;
		}

		// Interleaved stereo of one note, the wheel following `wheel` (seconds to a 14-bit value) block by block.
		template <class Wheel>
		std::vector<float> render(const Settings &settings, int note, Wheel wheel, double seconds, std::size_t &allocations)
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
			engine->noteOn(note, 0.9f);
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
			const bool started = b.getMeend() == 0.5;
			voices->applyMeend(1.0);
			const bool held = a.getMeend() == 1.0 && b.getMeend() == 1.0;
			a.release();
			voices->applyMeend(0.0);
			const bool released = a.getMeend() == 1.0 && b.getMeend() == 0.0;
			std::printf("  new note starts at the wheel %d, held notes follow %d, released note keeps its pull %d\n", started, held, released);
			return started && held && released;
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
			return allocations == 0 && rest > 0.0 && expected > 5.0 && cents(bent - expected) < CENTS_TOLERANCE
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
			std::printf("  live pull %+.3f st, released %+.3f st, pre-pulled then released %+.3f st, allocations %zu\n",
				held, back, landed, allocations);
			bool ok = finite && allocations == 0 && std::abs(held - 7.0) < 0.1 && std::abs(back) < 0.1 && std::abs(landed) < 0.1;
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
			check("Live and pre-pulled meend, settled and released", live(wavPath));
	}
}
