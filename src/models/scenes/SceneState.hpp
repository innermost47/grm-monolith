// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/scenes/SceneTiming.hpp"
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// One scene: its tempo and its meter, and which of its patterns each track plays there (PatternStore holds them).
	struct SceneState
	{
		std::atomic<SceneTiming> timing{};
		std::array<std::atomic<int>, SEQ_TRACKS> chosen{};
	};
}
