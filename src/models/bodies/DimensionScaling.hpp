// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/ScalingRole.hpp"

namespace instrument
{
	// One dimension of a body across the keyboard: x ~ f^exponent, held within `spread` (dex per decade of
	// frequency) when Scaled.
	struct DimensionScaling
	{
		ScalingRole role = ScalingRole::Pinned;
		double exponent = 0.0;
		double spread = 0.0;
		double ceiling = 0.0; // m.Hz: the dimension never exceeds ceiling / f (0: no limit)

		static DimensionScaling pinned() { return {}; }
		static DimensionScaling free() { return {ScalingRole::Free, 0.0, 0.0}; }
		static DimensionScaling scaled(double exponent, double spread) { return {ScalingRole::Scaled, exponent, spread}; }
	};
}
