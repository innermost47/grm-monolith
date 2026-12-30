// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/feel/RhythmFigure.hpp"

namespace instrument
{
	// The figure that one musician repeats, and how sure that is.
	struct HeardFigure
	{
		RhythmFigure figure;
		int cycles = 0; // that it has been heard for
		double bars = 0.0, sure = 0.0;
	};
}
