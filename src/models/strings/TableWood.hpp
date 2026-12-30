// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a table is made of. The grain runs along the strings.
	struct TableWood
	{
		const char *name;
		double density;		  // kg/m^3
		double along, across; // Pa, Young's moduli in the plane of the table
		double shear;		  // Pa, in the same plane
		double poisson;		  // strain across the grain for a pull along it
		double loss;		  // 1/Q of the assembled table
		double stretched = 0.0; // m, how thick a skin is once it is stretched and dry, 0 for a wood
		bool skin() const { return stretched > 0.0; }
	};
}
