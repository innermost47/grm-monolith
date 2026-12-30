// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/feel/answer/StrokeSpot.hpp"

namespace instrument
{
	// One of the heads under the hands of a musician: how wide it is, and its strokes. bols: the stroke of both hands that each of them is
	// a half of ("Dha"), empty for one that stands alone.
	struct PlayerHead
	{
		double width = 0.0; // m
		std::vector<StrokeSpot> spots;
		std::vector<std::string> bols;
	};
}
