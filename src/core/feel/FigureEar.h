// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"
#include "models/feel/HeardFigure.hpp"
#include "models/feel/Pocket.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// Looks for what a musician repeats: half a bar, a bar or two, the shortest that explains what he plays. Each stroke is first brought back to
	// its place, without his swing and his delay (PocketEar). An even row of strokes is no figure: it is the beat. Neither allocates nor waits.
	class FigureEar
	{
	public:
		// The cycles end at `now`; bars begin at `origin`. Quarters.
		static HeardFigure listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket);
		// How well the bar that ends at `now` agrees with a figure, 0 to 1; below 0 when nothing says it.
		static double agrees(const RhythmFigure &figure, const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket);
		static double alike(const RhythmFigure &a, const RhythmFigure &b);

		static constexpr int LINE = 4 * RhythmFigure::MOST;
		using Line = std::array<float, LINE>; // the cells before now; UNSURE where a stroke may not be his
		static constexpr float UNSURE = -1.0f;
		static void lay(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket, Line &line);

	private:
		static bool isPlain(const RhythmFigure &figure);
	};
}
