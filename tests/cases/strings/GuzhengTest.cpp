// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/GuzhengTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/strings/Meend.h"
#include "core/strings/MeendConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/StringTopology.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool GuzhengTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		auto settings = ParameterRegistry::defaults();
		settings.values.at("m1_string_set") = Guzheng;
		settings.values.at("m1_exciter") = ExciterPluck;
		settings.values.at("m2_geom") = GEOM_OFF;
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		const auto &map = model->noteMaps[0];
		const auto &module = model->modules[0];

		double low = 1e9, high = 0.0;
		for (int i = 0; i < courses::GUZHENG_COUNT; ++i)
		{
			const auto wire = StringSetSolver::wire(Guzheng, i);
			low = std::min(low, wire.tension);
			high = std::max(high, wire.tension);
			if (i % 4 == 0)
				std::printf("  string %2d: %6.1f Hz, %4.0f mm, %3.0f N, core %.2f mm\n", 21 - i, wire.hz, wire.length * 1e3, wire.tension, wire.core * 1e3);
		}
		std::printf("  tensions %.0f to %.0f N\n", low, high);
		check(std::abs(StringSetSolver::wire(Guzheng, 0).tension / 400.0 - 1.0) < 0.02, "the lowest string has its published tension (400 N)");
		check(low > 100.0 && high < 500.0, "every string is under a playable tension");

		// Zhang et al.: E I = 220 GPa x the core's section moment, against T L^2.
		const auto bass = NoteScaling::apply(module, map, Tuning::noteFrequency(38));
		double dispersion = 0.0;
		StringTopology::modalProperties(bass, Tuning::noteFrequency(38), dispersion);
		std::printf("  inharmonicity of the lowest string: B = %.2e\n", dispersion);
		check(dispersion > 1e-5 && dispersion < 2e-4, "a wound string bends like its core, not like a rod");

		// F between E and F#: the E string, tighter.
		const auto open = NoteScaling::apply(module, map, Tuning::noteFrequency(64)), pressed = NoteScaling::apply(module, map, Tuning::noteFrequency(65));
		check(std::abs(open.size / pressed.size - 1.0) < 1e-6 && pressed.tension > 1.1 * open.tension, "a note between two strings presses the lower one");

		auto held = module;
		held.meend = 1.0;
		double hz = Tuning::noteFrequency(64);
		const auto bent = NoteScaling::pulled(held, map, hz);
		const double rise = SEMITONES_PER_OCTAVE * std::log2(hz / Tuning::noteFrequency(64));
		std::printf("  the wheel presses E4 by %.1f mm: %+.3f st\n", map.meend[NoteScaling::wireNote(Tuning::noteFrequency(64))].reach * 1e3, rise);
		check(std::abs(rise - meend::PRESS_SEMITONES) < 0.01 && bent.size == open.size, "the wheel presses the string without moving its bridge");
		return ok;
	}
}
