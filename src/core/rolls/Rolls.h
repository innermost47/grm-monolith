// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/SeededChance.hpp"
#include "core/feel/answer/StrokeParts.h"
#include "models/feel/answer/GrooveSheet.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// The rolls that a base leaves room for, each towards a stroke that it falls on. Short or long, it can be taken up at two places
	// (GrooveStroke::start). Whether it is played is said at that moment (RollTurn). Neither allocates nor waits.
	class Rolls
	{
	public:
		Rolls(const SequencerGrid &itsGrid, const StrokeParts &itsParts, double secondsOfAStep, const SeededChance &itsChance) : grid(itsGrid), parts(itsParts), chance(itsChance), seconds(secondsOfAStep) {}
		void towards(const GrooveSheet &base, GrooveSheet &found) const; // added to `found`

	private:
		int cuts(double span) const; // how many strokes the hands give in it, 0 for none
		static bool isFree(const GrooveSheet &base, double from, double to); // nothing strictly between
		static bool isStruck(const GrooveSheet &base, double at);
		void add(double from, double target, double span, double rank, int id, bool longer, const GrooveSheet &base, GrooveSheet &found) const;

		const SequencerGrid grid;
		const StrokeParts &parts;
		const SeededChance chance;
		const double seconds;
	};
}
