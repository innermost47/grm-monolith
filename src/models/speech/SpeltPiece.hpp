// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace instrument
{
	// Letters that are said together, and the sounds they make: none for those that are silent.
	struct SpeltPiece
	{
		int from = 0, length = 0;
		std::vector<int> sounds; // of SpokenSounds
	};
}
