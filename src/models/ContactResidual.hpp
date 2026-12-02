// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A contact point's share of the modes above a bank (modal truncation residual): the force high-passed at the
	// bank's top mode drives a resistance, the point yields and radiates through it.
	struct ContactResidual
	{
		double input = 0.0, output = 0.0; // N: the point's force, high-passed
		double displacement = 0.0;		  // m the point has yielded through the modes above the bank
	};
}
