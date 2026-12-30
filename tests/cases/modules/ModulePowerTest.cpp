// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/modules/ModulePowerTest.h"
#include <cstdio>
#include "core/modules/ModulePower.hpp"
#include "models/RenderScenario.hpp"
#include "support/render/OfflineRenderer.h"

namespace grmtest
{
	bool ModulePowerTest::run()
	{
		using namespace instrument;
		const auto render = [](std::vector<std::pair<std::string, float>> changes)
		{
			RenderScenario s;
			s.durationSeconds = 1.0;
			s.parameterOverrides = std::move(changes);
			s.events = {ScenarioEvent::noteOn(0, 57, 0.8f), ScenarioEvent::noteOff(0.6, 57)};
			return OfflineRenderer().render(s);
		};
		const std::string first = std::string("m1_") + power::ID;
		const auto plain = render({}), on = render({{first, 1.0f}}), off = render({{first, 0.0f}});
		const auto bodiless = render({{"m1_geom", static_cast<float>(GEOM_OFF)}});
		const bool same = plain == on, silent = off == bodiless, heard = off != plain;
		std::printf("  on by default %d, off as without a body %d, the switch is heard %d\n", same, silent, heard);
		return same && silent && heard;
	}
}
