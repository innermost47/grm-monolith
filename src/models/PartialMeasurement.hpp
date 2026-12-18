// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A resolved spectral peak with a known partial number and absolute uncertainty.
	struct PartialMeasurement
	{
		int order;
		double hz, sigmaHz;
	};
}
