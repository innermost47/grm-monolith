// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/MaterialProperties.hpp"
#include "models/WireLoss.hpp"

namespace instrument
{
	// What a bare round wire loses, from its size, its matter and how tight it is.
	class WireLossSolver
	{
	public:
		// Diameter in m, tension in N.
		static WireLoss solve(double diameter, const MaterialProperties &matter, double tension);
	};
}
