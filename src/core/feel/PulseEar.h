// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"
#include "models/feel/Pocket.hpp"
#include "models/feel/Pulse.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// Whether a musician holds the time or floats over it. Not whether he is on the grid: a syncope that comes back is as clear as a beat, and so
	// is a hand that is always late. Neither allocates nor waits.
	class PulseEar
	{
	public:
		static Pulse listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket);
	};
}
