// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>
#include "models/ScenarioEvent.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	struct RenderScenario
	{
		std::string name;
		double sampleRate = DEFAULT_SAMPLE_RATE;
		double durationSeconds = 1.0;
		std::vector<std::pair<std::string, float>> parameterOverrides;
		std::vector<ScenarioEvent> events;
		bool playing = false; // the music plays, on 120 BPM: whoever breathes in time follows it
	};
}
