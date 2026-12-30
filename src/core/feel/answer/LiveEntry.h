// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"
#include "core/dice/SeededChance.hpp"
#include "core/feel/answer/StrokeParts.h"
#include "models/feel/answer/GrooveSheet.hpp"
#include "models/feel/answer/LiveStroke.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// How a drummer comes in: a track that was launched waits for its bar, and he plays up to it. He takes the last figure that he has heard,
	// its accents on the strokes that carry, tightens it as much as the energy asks, and grows towards the first beat. Nothing is written.
	class LiveEntry
	{
	public:
		LiveEntry(const SequencerGrid &itsBar, double secondsOfAStep, const SeededChance &itsChance) : grid(itsBar), seconds(secondsOfAStep), chance(itsChance) {}

		// barStart, now: quarters of the song. energy: 0 as written, 1 at the fullest. The plan is in steps of the bar, the first beat of the
		// next one last of all. It stays empty when nothing was heard.
		void plan(const FeelFigure &heard, double barStart, double now, double energy, const StrokeSpot *spots, int count, LivePlan &found) const;

	private:
		using Heard = std::array<float, SEQ_CAPACITY>;
		int listen(const FeelFigure &heard, double barStart, double now, Heard &strokes) const; // how many, brought back to one bar
		void take(const Heard &strokes, const StrokeParts &parts, GrooveSheet &base) const;

		const SequencerGrid grid;
		const double seconds;
		const SeededChance chance;
	};
}
