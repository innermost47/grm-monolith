// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Vocal folds at rest, in metres: their length, their height along the airway, and the depth of their three layers.
	struct FoldAnatomy
	{
		double length, height;
		double mucosa, ligament, muscle;

		constexpr FoldAnatomy times(double size) const { return {length * size, height * size, mucosa * size, ligament * size, muscle * size}; }
	};
}
