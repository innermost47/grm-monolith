// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// SI except stiffness in N/mm^p, as measured in Stulov's compression tests.
	struct HammerSpec
	{
		double mass = 0.0;
		double exponent = 0.0;
		double memory = 0.0;
		double relaxation = 0.0;
		double stiffness = 0.0;
		double widthFraction = 0.0;
	};
}
