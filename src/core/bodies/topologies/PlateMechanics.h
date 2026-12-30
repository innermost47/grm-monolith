// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"

namespace instrument
{
	// Thin plate (Kirchhoff) quantities shared by the rectangular plate and the bell.
	class PlateMechanics
	{
	public:
		// sqrt(D / (rho h)) with D = E h^3 / (12 (1 - nu^2)), in m^2/s.
		static double flexuralFactor(const BodyModuleParams &params);

		// Drive-point impedance of an infinite plate, Z = 8 sqrt(D rho h)
		// (Cremer, Heckl & Petersson, Structure-Borne Sound, 3rd ed., table 4.1).
		static double pointImpedance(const BodyModuleParams &params);
	};
}
