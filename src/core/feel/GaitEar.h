// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"

namespace instrument
{
	// How fast a musician plays, against the plain speed of the tempo: eighths, or what lasts as long when they would be too short or too
	// long. In doublings: 1 is twice as fast. What lies between most of his strokes counts, neither a grace note nor a rest.
	class GaitEar
	{
	public:
		static constexpr double SILENT = -1.0e9, UNCLEAR = 1.0e9; // nobody; too few strokes to say
		static double listen(const FeelFigure &heard, double bar, double now, double secondsPerQuarter);
		static double plain(double secondsPerQuarter); // quarters
	};
}
