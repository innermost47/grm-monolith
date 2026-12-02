// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Measured elastic properties of a material and the relative spread of the published values.
	struct MaterialProperties
	{
		const char *name;
		double density;		   // kg/m^3
		double young;		   // Pa
		double poisson;		   // dimensionless
		double densitySpread;  // relative (1 sigma)
		double youngSpread;	   // relative (1 sigma)
	};
}
