// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "models/strings/TableFigure.hpp"

namespace instrument
{
	// How high each point of a table stands now, seen from above.
	struct TableRelief
	{
		static constexpr int SIDE = TableFigure::SIDE;
		std::vector<float> height; // -1 to 1, in the order of a figure; empty when it is still

		// On a square from -1 to 1 over the free table: to the right, and towards the tail. 0 beyond.
		float at(float across, float along) const
		{
			if (height.empty() || std::abs(across) >= 1.0f || std::abs(along) >= 1.0f)
				return 0.0f;
			const float column = 0.5f * (across + 1.0f) * (SIDE - 1), row = 0.5f * (1.0f - along) * (SIDE - 1);
			const int c = std::min(static_cast<int>(column), SIDE - 2), r = std::min(static_cast<int>(row), SIDE - 2);
			const float right = column - static_cast<float>(c), up = row - static_cast<float>(r);
			const auto *corner = &height[static_cast<std::size_t>(r * SIDE + c)];
			return (1.0f - up) * (corner[0] + right * (corner[1] - corner[0])) + up * (corner[SIDE] + right * (corner[SIDE + 1] - corner[SIDE]));
		}
	};
}
