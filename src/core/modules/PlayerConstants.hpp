// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/drums/DrumId.hpp"

// One musician for several modules.
namespace instrument::player
{
	constexpr const char *ID = "player"; // of a module: ALONE, or the musician who plays it
	constexpr int ALONE = 0, MUSICIANS = NUM_MODULES / 2;
	constexpr const char *NAMES[MUSICIANS + 1] = {"Its own", "First", "Second"};
	// Drums that one person plays wherever they are played.
	constexpr int PAIRS[][2]{{DrumTabla, DrumBayan}};
	constexpr int HANDS = 2;
	// Among all the strokes of a musician, from the deepest to the lightest: how far those of both hands go, and where the others start.
	constexpr double BOTH_TO = 0.3, ONE_FROM = 0.15;
}
