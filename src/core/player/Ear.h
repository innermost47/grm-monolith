// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Listens to something that vibrates and tells how far it is from the wanted pitch, over its last two periods, so that a
	// voice breaking into twos keeps its pitch.
	class Ear
	{
	public:
		// `deafness`: how far back a swing must go, against the largest lately, to count as one.
		explicit Ear(double deafness = 0.0) : least(deafness) {}
		void reset() { *this = Ear(least); }
		// The wanted pitch over the one heard, once a period; 0 in between and while there is nothing to compare.
		double hear(double position, double wanted, double dt);
		int periods() const { return count; }

	private:
		double least, middle = 0.0, last = 0.0, clock = 0.0, deepest = 0.0, crossed[3] = {};
		int count = 0;
		bool back = false;
	};
}
