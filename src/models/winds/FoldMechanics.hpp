// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Vocal folds as a singer holds them for a note: a cover in two masses, upper and lower, over a body.
	struct FoldMechanics
	{
		double length = 0.016, height = 0.003, lowerHeight = 0.001; // m
		double lowerMass = 0.0, upperMass = 0.0, bodyMass = 0.0;	// kg
		double lowerSpring = 0.0, upperSpring = 0.0, bodySpring = 0.0, link = 0.0; // N/m
		double lowerDamping = 0.1, upperDamping = 0.6; // of critical (Story & Titze, JASA 97, 1995)
		double hardening = 1e6;						   // 1/m^2, cubic part of the springs (Story & Titze 1995)
		double contact = 3.0, contactDamping = 1.0;	   // of a spring, and of critical, added where they touch
		bool tethered = false; // at both ends, as lips are: their middle opens first, and the most
		double lowerString = 0.0, upperString = 0.0, bodyString = 0.0; // N/m: the part of each spring that is a string stretched from front to back (SlicedFolds)
		double bodyDamping = 0.1; // of critical

		// Hz, of the cover moving over the body: near the pitch they will sing.
		double frequency() const;
	};
}
