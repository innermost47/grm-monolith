// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/DimensionScaling.hpp"

namespace instrument
{
	// How an instrument family spreads a change of note over a body's size, thickness and tension.
	// At most one dimension is Free: the body's law then fixes it.
	struct ScalingLaw
	{
		DimensionScaling size = DimensionScaling::free();
		DimensionScaling thickness = DimensionScaling::pinned();
		DimensionScaling tension = DimensionScaling::pinned();
	};
}
