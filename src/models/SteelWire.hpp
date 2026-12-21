// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One open steel wire. SI units except Hz and dimensionless B.
	struct SteelWire
	{
		double hz, length, tension, dispersion, port, mass;
	};
}
