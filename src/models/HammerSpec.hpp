// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// SI except lengths of compression in mm: stiffness in N/mm^p as measured in Stulov's compression tests, or in N
	// for flesh, F = stiffness (exp(growth x) - 1).
	struct HammerSpec
	{
		double mass = 0.0;
		double exponent = 0.0;
		double memory = 0.0;
		double relaxation = 0.0;
		double stiffness = 0.0;
		double widthFraction = 0.0;
		double growth = 0.0; // 1/mm, 0: the power law of felt
		double lift = 0.0;	 // m/s^2 taking the striker back, besides gravity
	};
}
