// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/feel/HeardFigure.hpp"

namespace instrument
{
	// The figure that an accompanist has taken up. It only changes on a first beat. One bar that goes elsewhere does not take it away, a
	// figure that insists takes its place at once; after a silence it stays for a while, then goes little by little. Neither allocates nor waits.
	class FigureHold
	{
	public:
		static constexpr int NOBODY = -1;
		FigureHold() = default;
		void reset() { *this = FigureHold(name + 1); }

		// Once a bar. The surest figure that is heard and whose it is; how the last bar of the one whose figure this is agrees with it, below 0
		// when he was silent (FigureEar::agrees).
		void turn(const HeardFigure &heard, int whose, double agreement);

		const RhythmFigure &figure() const { return held; }
		int source() const { return from; }
		double weight() const { return whole; } // 0 to 1
		unsigned identity() const { return name; } // another one for each figure

	private:
		explicit FigureHold(unsigned its) : name(its) {}
		RhythmFigure held;
		int from = NOBODY, silent = 0;
		double whole = 0.0, trust = 0.0;
		unsigned name = 0;
	};
}
