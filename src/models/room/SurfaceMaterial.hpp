// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Measured random-incidence absorption coefficients of a room surface, per octave band from
	// SURFACE_TABLE_CENTRES_HZ[0]. Only the first `measuredBands` are measured.
	struct SurfaceMaterial
	{
		const char *name;
		double alpha[SURFACE_TABLE_BANDS];
		int measuredBands;
	};
}
