// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

// Dice that throw by themselves, and the settings that Feel replaced.
namespace instrument::dice
{
	// Retired (ParamDef::retired).
	constexpr const char *INTENSITY_ID = "dice_intensity", *FLOOR_ID = "dice_floor", *WAVE_ID = "dice_wave";

	// In bars.
	constexpr int EVERY[]{2, 4, 8, 16}, USUAL_EVERY = 4;
}
