// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "models/scenes/Lineup.hpp"
#include "models/modules/Model.hpp"

namespace instrument
{
	// A scene's sound solved ahead of its bar line: the scene, the version of its sound (SceneSounds), the instruments
	// its patterns have, and the model.
	struct SceneModel
	{
		int scene = -1;
		std::uint32_t version = 0;
		Lineup lineup;
		Model model;
	};
}
