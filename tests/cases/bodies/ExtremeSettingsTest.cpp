// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/bodies/ExtremeSettingsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/engine/CoreConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/reference/TestPart.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double DURATION_SECONDS = 2.0;
		constexpr double STEP_SECONDS = 0.125;
		constexpr double SWEEP_START_SECONDS = 0.2;
		constexpr int SWEEP_STEPS = 40;
		constexpr double SWEEP_STEP_SECONDS = 0.02;
		constexpr double LOSS_START = 5e-4;
		constexpr double TAIL_SECONDS = 0.5;
		constexpr float MIN_TAIL_PEAK = 1e-3f; // the other track still sounds

		struct Outcome
		{
			bool finite = true;
			float tailPeak = 0.0f;
		};

		// Track 0 (the default string) and track 1 (the body under test) play every step while the loss of the
		// body under test is turned from its default to its maximum, as a hand pushes the knob.
		Outcome render(int geom, int exciter)
		{
			RenderScenario s;
			s.name = "extreme_loss";
			s.durationSeconds = DURATION_SECONDS;
			const std::string module = ParameterRegistry::modulePrefix(1);
			s.parameterOverrides = {{module + "geom", static_cast<float>(geom)}, {module + "exciter", static_cast<float>(exciter)}};
			for (double t = 0.0; t < DURATION_SECONDS; t += STEP_SECONDS)
			{
				s.events.push_back(ScenarioEvent::sequencerTrigger(t, 0, 48, 0.8f));
				s.events.push_back(ScenarioEvent::sequencerTrigger(t, 1, 48, 0.8f));
			}
			for (int k = 0; k <= SWEEP_STEPS; ++k)
			{
				ScenarioEvent e;
				e.timeSeconds = SWEEP_START_SECONDS + SWEEP_STEP_SECONDS * k;
				e.type = ScenarioEventType::ParameterChange;
				e.parameterId = module + "loss";
				e.parameterValue = static_cast<float>(LOSS_START * std::pow(PARAM_LOSS_MAX / LOSS_START, static_cast<double>(k) / SWEEP_STEPS));
				s.events.push_back(e);
			}
			std::stable_sort(s.events.begin(), s.events.end(), [](const ScenarioEvent &a, const ScenarioEvent &b)
							 { return a.timeSeconds < b.timeSeconds; });

			const auto out = OfflineRenderer().render(s);
			const std::size_t tailStart = out.size() - static_cast<std::size_t>(TAIL_SECONDS * s.sampleRate) * 2;
			Outcome o;
			for (std::size_t i = 0; i < out.size(); ++i)
			{
				o.finite &= std::isfinite(out[i]);
				if (i >= tailStart && std::isfinite(out[i]))
					o.tailPeak = std::fmax(o.tailPeak, std::abs(out[i]));
			}
			return o;
		}
	}

	bool ExtremeSettingsTest::run()
	{
		int broken = 0, rendered = 0, place = 0;
		float quietest = 1.0f;
		for (int geom = GEOM_STRING; geom < GEOM_COUNT; ++geom)
		{
			for (int exciter = 0; exciter < EXCITER_TYPE_COUNT; ++exciter)
			{
				if (!TestPart::current().holds(place++))
					continue;
				++rendered;
				const Outcome o = render(geom, exciter);
				quietest = std::fmin(quietest, o.tailPeak);
				if (!o.finite || o.tailPeak < MIN_TAIL_PEAK)
				{
					++broken;
					std::printf("    body %d, exciter %d: %s, last 0.5 s peak %.4f\n", geom, exciter, o.finite ? "finite" : "NOT FINITE", o.tailPeak);
				}
			}
		}
		const bool ok = broken == 0;
		std::printf("[%s] loss pushed to its maximum while the sequencer plays, every body and exciter (%d of %d here): %d broken, quietest tail %.3f (need > %.3f)\n",
					ok ? "PASS" : "FAIL", rendered, place, broken, quietest, MIN_TAIL_PEAK);
		return ok;
	}
}
