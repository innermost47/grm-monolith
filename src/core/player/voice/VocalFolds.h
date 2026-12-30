// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldMechanics.hpp"

namespace instrument
{
	// A pair of folds across the airway, moving under the pressures around it: a lower and an upper mass over a body
	// (Story & Titze, "Voice simulation with a body-cover model of the vocal folds", JASA 97, 1995). They meet in front
	// and stand apart behind, so they close from front to back. Lips are such a pair, tethered at both ends.
	class VocalFolds
	{
	public:
		void reset();
		void hold(const FoldMechanics &folds) { held = folds; }
		// How the arytenoids hold them (m): `apart` is half the distance left all along, `behind`
		// half of what is added at the back.
		void adduct(double apart, double behind)
		{
			rest = apart;
			gap = behind;
		}
		// `tension` multiplies every spring: the fine tuning of a singer who listens.
		void move(double under, double above, double tension, double dt);
		double area() const; // m^2, of the narrower of the two levels
		double lowerPosition() const { return lower.x; } // m, from its place at rest

	private:
		struct Mass { double x = 0.0, v = 0.0; };
		double openingAt(double x) const;
		double contactAt(double x, double &share) const;
		FoldMechanics held;
		Mass lower, upper, body;
		double rest = 0.0, gap = 0.0;
	};
}
