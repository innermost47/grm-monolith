// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Linearised uncertainties are conditional on the supplied observation errors.
	struct StringEstimate
	{
		double idealHz, inharmonicity;
		double idealSigmaHz, dispersionSigma;
		double cost;
	};
}
