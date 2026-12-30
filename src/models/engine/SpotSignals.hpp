// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/modules/PlaceConstants.hpp"

namespace instrument
{
	// One sample of every instrument as it leaves its spot: what it radiates, and its panned output (the direct sound, its pan
	// modulation included). A room reads the first ones alone, up to the last that is taken (RoomConfig::spots).
	struct SpotSignals
	{
		double source[place::SPOTS] = {};
		double left[place::SPOTS] = {};
		double right[place::SPOTS] = {};
	};
}
