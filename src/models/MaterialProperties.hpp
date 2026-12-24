// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Measured elastic properties of a material, the relative spread of the published values, and what a string made of it loses.
	struct MaterialProperties
	{
		const char *name;
		double density;		   // kg/m^3
		double young;		   // Pa
		double poisson;		   // dimensionless
		double densitySpread;  // relative (1 sigma)
		double youngSpread;	   // relative (1 sigma)
		double bendingLoss;	   // 1/Q of what bends
		double innerLoss;	   // 1/Q of a stretched string, the same at every frequency
	};
}
