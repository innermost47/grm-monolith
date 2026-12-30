// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/answer/HandClock.h"
#include "models/feel/Pocket.hpp"
#include "models/sequencer/SequencerGrid.hpp"
#include "models/feel/answer/StrokeMoment.hpp"

namespace instrument
{
	// Where a musician lands each of his strokes: his two hands, and what he hears of the others. All his strokes go through it, in their
	// order, those that stay on the grid too: his hands gave them. Neither allocates nor waits.
	class StrokeTiming
	{
	public:
		void rest() { *this = {}; }
		// Quarters after its place, below 0 before it. The strokes of one head keep their order, those of one moment stay together. loose: see timing::LOOSE_ID; rising: of the energy (AttackField).
		double place(const StrokeMoment &stroke, const SequencerGrid &grid, const Pocket &pocket, double loose, double rising, double secondsPerQuarter);

	private:
		struct Landed
		{
			double quarter = -1.0, at = -1.0; // where it was written, where it was put
		};
		HandClock hands;
		std::array<Landed, NUM_MODULES> last; // of each head
		double time = 0.0, quarter = -1.0; // of the last one; its own time: a tempo that moves does not move what has been played
	};
}
