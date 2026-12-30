// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/feel/HeardStep.hpp"

namespace instrument
{
	// What all the others play while a track is drawn, over its own grid.
	struct Company
	{
		std::vector<int> strokes;	 // how many of them strike, step by step
		std::vector<unsigned> notes; // that ring there, one bit for each of the twelve
		std::vector<double> registers; // the middle note of each that has notes
		int players = 0;

		// One more, that plays something.
		void add(const std::vector<HeardStep> &played)
		{
			strokes.resize(played.size());
			notes.resize(played.size());
			bool any = false;
			for (std::size_t i = 0; i < played.size(); ++i)
			{
				strokes[i] += played[i].struck ? 1 : 0;
				notes[i] |= played[i].notes;
				any |= played[i].struck;
			}
			players += any ? 1 : 0;
		}
	};
}
