// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/GoldenRenderTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "support/stage/ScenarioCatalog.h"

namespace grmtest
{
	GoldenRenderTest::GoldenRenderTest(GoldenStore s, Mode m) : store(std::move(s)), mode(m) {}

	bool GoldenRenderTest::run()
	{
		bool allPassed = true;
		for (const auto &scenario : ScenarioCatalog::build())
		{
			const auto rendered = renderer.render(scenario);
			if (mode == Mode::Record)
			{
				store.write(scenario.name, rendered);
				std::printf("[RECORD] %-28s %zu samples\n", scenario.name.c_str(), rendered.size());
				continue;
			}
			allPassed = compare(scenario, rendered) && allPassed;
		}
		return allPassed;
	}

	bool GoldenRenderTest::compare(const RenderScenario &scenario, const std::vector<float> &rendered) const
	{
		std::vector<float> reference;
		if (!store.read(scenario.name, reference))
		{
			std::printf("[FAIL]   %-28s missing reference (run with --record first)\n", scenario.name.c_str());
			return false;
		}
		if (reference.size() != rendered.size())
		{
			std::printf("[FAIL]   %-28s length %zu != reference %zu\n", scenario.name.c_str(), rendered.size(), reference.size());
			return false;
		}

		float maxDiff = 0.0f;
		float peak = 0.0f;
		for (size_t i = 0; i < rendered.size(); ++i)
		{
			if (!std::isfinite(rendered[i]))
			{
				std::printf("[FAIL]   %-28s non-finite sample at %zu\n", scenario.name.c_str(), i);
				return false;
			}
			maxDiff = std::max(maxDiff, std::abs(rendered[i] - reference[i]));
			peak = std::max(peak, std::abs(rendered[i]));
		}

		const bool clipped = peak >= 1.0f;
		if (clipped)
			std::printf("[FAIL]   %-28s reaches full scale (peak %.4f)\n", scenario.name.c_str(), peak);
		const bool passed = maxDiff <= GOLDEN_TOLERANCE && !clipped;
		std::printf("[%s]   %-28s max diff %.3e  peak %.4f\n", passed ? "PASS" : "FAIL", scenario.name.c_str(), maxDiff, peak);
		return passed;
	}
}
