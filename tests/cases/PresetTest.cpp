// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PresetTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/FactoryPresetLibrary.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "models/RenderScenario.hpp"
#include "support/OfflineRenderer.h"

namespace grmtest
{
	namespace
	{
		constexpr double MIN_LEVEL_DB = -60.0;

		const instrument::ParamDef *find(const std::string &id)
		{
			for (const auto &def : instrument::ParameterRegistry::definitions())
			{
				if (def.id == id)
					return &def;
			}
			return nullptr;
		}
	}

	bool PresetTest::run()
	{
		bool ok = true;
		OfflineRenderer renderer;

		for (const auto &preset : instrument::FactoryPresetLibrary::presets())
		{
			bool valid = true;
			for (const auto &[id, value] : preset.values)
			{
				const auto *def = find(id);
				if (def == nullptr || value < def->min || value > def->max)
				{
					std::printf("      %s: %s = %g is %s\n", preset.name.c_str(), id.c_str(), value, def ? "out of range" : "not a parameter");
					valid = false;
				}
			}

			instrument::Model model;
			const bool solved = instrument::NetworkSolver::solve(instrument::FactoryPresetLibrary::settingsOf(preset), 48000.0, model);

			RenderScenario s;
			s.durationSeconds = 1.5;
			s.parameterOverrides = preset.values;
			s.events = {ScenarioEvent::noteOn(0.0, 57, 0.9f), ScenarioEvent::noteOff(1.0, 57)};
			const auto samples = renderer.render(s);
			double energy = 0.0, peak = 0.0;
			bool finite = true;
			for (float x : samples)
			{
				finite &= std::isfinite(x);
				energy += static_cast<double>(x) * x;
				peak = std::max(peak, static_cast<double>(std::abs(x)));
			}
			const double level = 10.0 * std::log10(energy / static_cast<double>(samples.size()) + 1e-30);
			const bool passed = valid && solved && finite && level > MIN_LEVEL_DB && peak < 1.0;
			ok &= passed;
			std::printf("[%s] %-18s %-8s level %6.1f dB, peak %.3f\n", passed ? "PASS" : "FAIL", preset.name.c_str(), preset.category.c_str(), level, peak);
		}
		return ok;
	}
}
