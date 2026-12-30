// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/WheelTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine/KeyboardVoices.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "core/midi/WheelConstants.hpp"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool WheelTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr int KEY = 57;
		constexpr double SETTLE = 0.1, LISTEN = 0.25;
		struct Played
		{
			const char *name;
			int geom, exciter, set, range;
			double wheel, expected; // semitones
		};
		constexpr Played CASES[] = {
			{"guitar, up", GEOM_STRING, ExciterPluck, ClassicalGuitar, 2, 1.0, 2.0},
			{"sarod, down", GEOM_STRING, ExciterPluck, Sarod, 5, -1.0, -5.0},
			{"open tube, up", GEOM_OPEN_TUBE, ExciterBlow, GenericStrings, 2, 0.5, 1.0},
			{"wheel switched off", GEOM_STRING, ExciterPluck, ClassicalGuitar, 0, 1.0, 0.0},
			{"sitar, down", GEOM_STRING, ExciterPluck, Sitar, 2, -1.0, 0.0}};

		auto model = std::make_unique<Model>();
		auto voices = std::make_unique<KeyboardVoices>();
		const auto listen = [&](ModularVoice &voice, double seconds)
		{
			std::vector<double> out(static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE));
			for (auto &sample : out)
			{
				voice.tick(*model);
				sample = voice.getModuleOutput(0);
			}
			return out;
		};
		const auto semitones = [&](double hz) { return SEMITONES_PER_OCTAVE * std::log2(hz / Tuning::noteFrequency(KEY)); };
		const auto solve = [&](const Played &p)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_geom") = static_cast<float>(p.geom);
			settings.values.at("m1_exciter") = static_cast<float>(p.exciter);
			settings.values.at("m1_string_set") = static_cast<float>(p.set);
			settings.values.at("m1_bend_range") = static_cast<float>(p.range);
			settings.values.at("m2_geom") = GEOM_OFF;
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
		};
		const auto start = [&](double wheel, double vibrato, int key) -> ModularVoice &
		{
			voices->reset();
			voices->applyWheel(wheel);
			voices->applyVibrato(vibrato);
			return (*voices)[voices->attack(*model, key, 0.7, DEFAULT_SAMPLE_RATE)];
		};

		for (const auto &p : CASES)
		{
			if (!solve(p))
				return check(false, p.name), false;
			auto &voice = start(0.0, 0.0, KEY);
			listen(voice, SETTLE);
			voices->applyWheel(p.wheel);
			listen(voice, SETTLE);
			const double target = Tuning::noteFrequency(KEY) * std::exp2(p.expected / SEMITONES_PER_OCTAVE);
			const double bent = semitones(PitchDetector::detect(listen(voice, LISTEN), DEFAULT_SAMPLE_RATE, target));
			// The same pitch played by its own key: an instrument's own detuning is not the wheel's.
			auto &direct = start(0.0, 0.0, KEY + static_cast<int>(p.expected));
			listen(direct, 2.0 * SETTLE);
			const double expected = semitones(PitchDetector::detect(listen(direct, LISTEN), DEFAULT_SAMPLE_RATE, target));
			std::printf("  %-20s %+6.2f st, by its key %+6.2f\n", p.name, bent, expected);
			check(std::abs(bent - expected) < 0.06, "a held note follows the wheel");
		}

		// A bar's partials are not harmonic, which confuses the pitch detector: read its body.
		if (!solve({"bar, down", GEOM_BAR, ExciterStrike, GenericStrings, 12, -1.0, -12.0}))
			return false;
		auto &bar = start(-1.0, 0.0, KEY);
		listen(bar, SETTLE);
		check(std::abs(semitones(bar.body(0).playedFrequency()) + 12.0) < 1e-6, "a bar follows it down an octave");

		if (!solve(CASES[1]))
			return false;
		const auto &module = model->modules[0];
		auto bend = NoteScaling::apply(module, model->noteMaps[0], Tuning::noteFrequency(KEY));
		const auto rest = bend;
		bend.bend = 2.0;
		double hz = Tuning::noteFrequency(KEY);
		NoteScaling::bend(bend, &model->noteMaps[0], hz);
		check(bend.size < rest.size && bend.tension == rest.tension && std::abs(semitones(hz) - 2.0) < 1e-9, "without frets, the finger shortens the string at the same tension");

		auto &released = start(0.0, 0.0, KEY);
		listen(released, SETTLE);
		voices->releaseKey(*model, KEY, {});
		voices->applyWheel(1.0);
		listen(released, 0.05);
		check(released.body(0).bend() == 0.0, "a released note keeps its pitch");

		auto &vibrating = start(0.0, 1.0, KEY);
		double low = 0.0, high = 0.0;
		for (int i = 0; i < static_cast<int>(2.0 / wheels::VIBRATO_HZ * DEFAULT_SAMPLE_RATE); ++i)
		{
			vibrating.tick(*model);
			low = std::min(low, vibrating.body(0).bend());
			high = std::max(high, vibrating.body(0).bend());
		}
		std::printf("  modulation wheel: %+.2f to %+.2f st\n", low, high);
		check(std::abs(high - wheels::VIBRATO_SEMITONES) < 0.01 && std::abs(low + wheels::VIBRATO_SEMITONES) < 0.01, "the modulation wheel adds a vibrato");
		return ok;
	}
}
