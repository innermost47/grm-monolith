// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/dice/DrawnStep.hpp"
#include "models/feel/answer/GrooveStroke.hpp"
#include "models/modules/PlayerHead.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// Several heads under two hands, as one drum: its strokes are those of each head, and those that both hands give together. From the
	// deepest to the lightest: both hands, the wide heads, the narrow ones. One rhythm drawn on them is then shared out again.
	class PlayerHands
	{
	public:
		explicit PlayerHands(const std::vector<PlayerHead> &heads);

		std::vector<StrokeSpot> spots() const; // their keys are only known here
		// What falls to one head. taken: how many hands are elsewhere already, step by step; may be empty.
		std::vector<DrawnStep> partOf(int head, const std::vector<DrawnStep> &drawn, const std::vector<int> &taken = {}) const;
		std::vector<GrooveStroke> partOf(int head, const std::vector<GrooveStroke> &drawn) const;
		static std::vector<GrooveStroke> onto(const SequencerGrid &grid, const std::vector<GrooveStroke> &strokes, const SequencerGrid &from);
		// The same moments on the grid of another loop; what is beyond its end is left.
		static std::vector<DrawnStep> onto(const SequencerGrid &grid, const std::vector<DrawnStep> &steps, const SequencerGrid &from);
		static std::string bolOf(const std::string &stroke); // "Na (Dha)": "Dha"

	private:
		struct Hit
		{
			int head = 0, key = 0;
		};
		struct Stroke
		{
			std::vector<Hit> hits; // one for each hand
			double landing = 0.0, ring = 0.0;
		};
		std::vector<Stroke> strokes;
	};
}
