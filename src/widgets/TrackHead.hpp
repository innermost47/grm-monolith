// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>

// The columns at the left of the sequencer, the same for the open track and for the lines of the others: who plays and its buttons, then its
// patterns.
namespace trackHead
{
	constexpr int WIDTH = 270, LOOP = 46, LEFT = 12, BETWEEN = 2; // px: with the circle of the loop at its right, the edge of the names, the space between two buttons
	constexpr int patternsWidth(int track) { return std::clamp(track * 13 / 100, 116, 176); }
}
