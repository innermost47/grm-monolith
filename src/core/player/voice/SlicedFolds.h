// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldMechanics.hpp"
#include "models/winds/FoldSlices.hpp"

namespace instrument
{
	// The folds of someone who speaks: the masses of VocalFolds (Story & Titze 1995), in slices from front to back that pull on their
	// neighbours as a string does. Held at both ends, they part first where they are softest and close like a zip, never all at once.
	class SlicedFolds
	{
	public:
		void reset();
		void hold(const FoldMechanics &folds);
		// How the arytenoids hold them (m): `apart` is half the distance left all along, `behind` half of what is added at the back.
		void adduct(double apart, double behind) { rest = apart; gap = behind; }
		// Over `steps` of `dt`. `tension` multiplies every spring: the fine tuning of a singer who listens.
		void move(double under, double above, double tension, double dt, int steps);
		// Two folds that are not twins: one is that much tighter than the note asks, the other that much slacker.
		// Steinecke & Herzel, "Bifurcations in an asymmetric vocal fold model", JASA 97, 1995.
		void untwin(double share) { uneven = share; }
		// Loose flesh is not even: each slice of each side is tighter or slacker than its neighbours, by about that share.
		void ragged(double share);
		double area() const { return opened; } // m^2, of the narrower of the two levels
		double lowerPosition() const { return swing; } // m, of the lower edge from its place at rest, on the mean

	private:
		void between(GlottisSlices &half) const;
		FoldStep stepOf(double tension) const;
		FoldMechanics held;
		FoldLayer lower{}, upper{}, body{}; // for a tension of one
		FoldSlices sides[2];
		double uneven = 0.0, rest = 0.0, gap = 0.0, opened = 0.0, swing = 0.0;
	};
}
