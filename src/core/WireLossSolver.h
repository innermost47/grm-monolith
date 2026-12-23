// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/WireLoss.hpp"

namespace instrument
{
	// What a bare round wire loses, from its size, its metal and how tight it is.
	class WireLossSolver
	{
	public:
		// Diameter in m, density in kg/m3, Young's modulus in Pa, tension in N.
		static WireLoss solve(double diameter, double density, double young, double tension);
	};
}
