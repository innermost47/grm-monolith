// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/SeededChance.hpp"
#include "core/feel/answer/StrokeParts.h"
#include "models/feel/answer/GrooveSheet.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// A musical idea for a drum: a base that carries the bar and comes back in each, over which the ornaments go (Ornaments). Another seed is
	// another idea; the intensity only says how much of it is played.
	class Groove
	{
	public:
		Groove(const SequencerGrid &itsGrid, const StrokeParts &itsParts, const SeededChance &itsChance) : grid(itsGrid), parts(itsParts), chance(itsChance) {}
		void base(GrooveSheet &found) const;
		static double reach(double intensity); // the last rank that is played
		// The rank of a stroke beside another track: on its strokes, or in its silences.
		static double beside(double rank, bool struck, bool along);

	private:
		using Bar = std::array<bool, SEQ_CAPACITY>;
		int pulses(std::array<int, SEQ_CAPACITY> &found) const; // of a bar: what a foot would tap, twice as often
		void onBeats(Bar &deep, Bar &open) const;
		void spread(Bar &deep, Bar &open) const;

		const SequencerGrid grid;
		const StrokeParts &parts;
		const SeededChance chance;
	};
}
