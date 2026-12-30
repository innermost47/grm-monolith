// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	// One open steel wire. SI units except Hz and dimensionless B.
	struct SteelWire
	{
		double hz, length, tension, dispersion, port, mass;
		WireLoss loss;

		// The same wire, its peg turned: at a fixed length the tension follows the square of the pitch, the
		// dispersion its inverse and the reaction at the pins the pitch itself.
		SteelWire tuned(double ratio) const
		{
			const double square = ratio * ratio;
			return {hz * ratio, length, tension * square, dispersion / square, port * ratio, mass, loss.resized(1.0, square)};
		}
	};
}
