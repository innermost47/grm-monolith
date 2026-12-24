// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a body is made of, for what vibrates.
	struct Matter
	{
		double density = 0.0; // kg/m^3
		double young = 0.0;	  // Pa
		double poisson = 0.0;

		bool operator==(const Matter &o) const { return density == o.density && young == o.young && poisson == o.poisson; }
		bool operator!=(const Matter &o) const { return !(*this == o); }
	};
}
