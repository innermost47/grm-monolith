// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/AirwayModes.hpp"
#include "models/AirwayShape.hpp"

namespace instrument
{
	// The resonances of an airway from its shape alone: its air as masses and springs, between walls that yield, with the
	// losses of the walls (viscosity, heat, motion) and of the sound that leaves by the lips.
	class AirwayAcoustics
	{
	public:
		static AirwayModes solve(const AirwayShape &shape, int modes = AIRWAY_MODES);

	private:
		explicit AirwayAcoustics(const AirwayShape &shape);
		// How many resonances lie under this squared pulsation (Sturm), leaving the pivots of the elimination in `pivot`.
		int below(double square);
		void shapeAt(double square, double (&pressure)[AIRWAY_SECTIONS]);
		double decay(double pulsation, const double (&pressure)[AIRWAY_SECTIONS]) const;

		double step, area[AIRWAY_SECTIONS], wall[AIRWAY_SECTIONS]; // m, m^2, m^2
		double compliance[AIRWAY_SECTIONS], stiffness[AIRWAY_SECTIONS], inertance[AIRWAY_SECTIONS];
		double pivot[AIRWAY_SECTIONS] = {};
	};
}
