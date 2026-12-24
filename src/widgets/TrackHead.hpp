// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>

// The columns at the left of the sequencer, the same for the open track and for the lines of the others: who plays and its buttons, then its
// patterns. The circle of its loop closes the row.
namespace trackHead
{
	constexpr int WIDTH = 208, LOOP = 46, LEFT = 12, BETWEEN = 2; // px: of the names, of the circle of the loop at the far right; the edge of the names, the space between two buttons
	constexpr int ARROW = 12, NAME_PAD = 6; // px: the arrow that folds a track, what is left beside the name of its module
	constexpr int patternsWidth(int track) { return std::clamp(track * 13 / 100, 116, 176); }
}
