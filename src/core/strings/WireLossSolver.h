// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/MaterialProperties.hpp"
#include "models/piano/WireGauge.hpp"
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	// What a round wire loses, from its size, its matter and how tight it is.
	class WireLossSolver
	{
	public:
		// Diameter in m, tension in N.
		static WireLoss solve(double diameter, const MaterialProperties &matter, double tension);
		// Wound, it weighs `mass` a metre and stirs the air with its winding, but only its core bends. What the turns lose
		// against each other is not known, and left out.
		static WireLoss solve(const WireGauge &gauge, double mass, const MaterialProperties &matter, double tension);
	};
}
