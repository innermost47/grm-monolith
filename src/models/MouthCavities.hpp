// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <complex>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Series RLC branches of the player's mouth, in parallel with the glottis and the lungs
	// (Fletcher et al. 2006, Fig. 2d). Acoustic SI units.
	struct MouthCavities
	{
		static constexpr int CAPACITY = 5;
		int count = 0;
		double inertance[CAPACITY]{}, compliance[CAPACITY]{}, resistance[CAPACITY]{};

		// Impedance the lips see upstream (Pa s/m^3).
		std::complex<double> impedance(double hz) const
		{
			const std::complex<double> w(0.0, 2.0 * PI * hz);
			std::complex<double> admittance = 1.0 / (LIPS_LUNG_RESISTANCE + w * LIPS_GLOTTAL_INERTANCE);
			for (int k = 0; k < count; ++k)
				admittance += 1.0 / (resistance[k] + w * inertance[k] + 1.0 / (w * compliance[k]));
			return 1.0 / admittance;
		}
	};
}
