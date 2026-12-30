// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How far a phrase brings what was played to a grid. What was played stays written in each note (PhraseNote::drift).
	struct Quantize
	{
		static constexpr float STRAIGHT = 0.5f, LONGEST_SWING = 0.75f;
		double grid = 0.0;		// quarter notes, 0: as played
		bool triplets = false;	// three in the time of two
		float strength = 1.0f;	// of the way to the grid; what is left is the hand's own timing
		float swing = STRAIGHT; // of each pair of divisions, the share of the first: 2/3 is a triplet feel. Not of triplets
		bool ends = false;		// the notes stop on the grid too

		bool on() const { return grid > 0.0; }
		double division() const { return triplets ? grid * 2.0 / 3.0 : grid; }
		bool operator==(const Quantize &o) const
		{
			return grid == o.grid && triplets == o.triplets && strength == o.strength && swing == o.swing && ends == o.ends;
		}
		bool operator!=(const Quantize &o) const { return !(*this == o); }
	};
}
