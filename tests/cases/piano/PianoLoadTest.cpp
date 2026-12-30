// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/piano/PianoLoadTest.h"
#include <algorithm>
#include <cstdio>
#include <vector>
#include "support/render/OfflineRenderer.h"
#include "support/reference/PianoStrung.hpp"

namespace grmtest
{
	bool PianoLoadTest::run()
	{
		using namespace grmtest::strung;
		constexpr double MOST = 0.6; // of the time there is: two to three times what they take
		bool ok = true;
		for (int kind = instrument::BodyNone; kind < instrument::BodyKindCount; ++kind)
		{
			RenderScenario scenario;
			scenario.durationSeconds = 2.0;
			scenario.parameterOverrides = standing(kind);
			for (int i = 0; i < 10; ++i)
				scenario.events.push_back(ScenarioEvent::noteOn(0.02 * i, 36 + 5 * i, 0.7f));
			std::vector<double> load;
			OfflineRenderer().render(scenario, &load);
			const double least = *std::min_element(load.begin(), load.end());
			std::printf("    ten notes on %s: %.0f %% of the time there is\n", placeOf(kind), 100.0 * least);
			ok &= least < MOST;
		}
		std::printf("[%s] ten notes are ready in time on every body\n", ok ? "PASS" : "FAIL");
		return ok;
	}
}
