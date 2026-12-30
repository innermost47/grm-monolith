// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"
#include "models/feel/Pocket.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// Listens where a musician puts his strokes, against a grid that begins with the bars. A silence changes nothing: habits stay until he
	// plays otherwise. Everything comes from what was heard: the same song gives the same answer. Neither allocates nor waits.
	class PocketEar
	{
	public:
		// barOrigin, now: quarters. doubt: seconds of delay that may not be his.
		static Pocket listen(const FeelFigure &heard, const SequencerGrid &grid, double barOrigin, double now, double secondsPerQuarter, double doubt);
		// Where he would put this place of the grid, in quarters after it.
		static double swing(const Pocket &pocket, const SequencerGrid &grid, double fromBar);
		// The other way: the place that he meant by a stroke which landed there.
		static double straight(const Pocket &pocket, const SequencerGrid &grid, double fromBar);
	};
}
