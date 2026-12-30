// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "models/bodies/BodyResponse.hpp"

namespace instrument
{
	// How the table of a body moves in each of its lowest modes, seen from above, and what it sends, for whoever draws it.
	struct TableFigure
	{
		static constexpr int SIDE = 33, MODES = 24; // points across and along the free table, and modes

		struct Mode
		{
			float hz = 0.0f, width = 0.0f; // Hz, of the peak at half its power
			float port = 0.0f;			   // how much of it the strings move
			std::array<float, SIDE * SIDE> shape{}; // from the tail to the neck, left to right; 0 out of the table
		};
		std::vector<Mode> modes;
		BodyResponse response; // of the whole body
	};
}
