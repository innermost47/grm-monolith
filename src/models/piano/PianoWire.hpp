// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Published design values for one string of a course. Missing winding layers are zero.
	struct PianoWire
	{
		double lengthMm, strikeMm, tensionN, gramsPerMetre, coreMm, innerMm, outerMm;
	};
}
