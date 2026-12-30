// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The body as felt at the excitation point during the coming sample: the velocity it will have without
	// any new force (m/s), and how much a force of one newton changes that velocity (admittance, m/s/N).
	struct DrivePoint
	{
		double freeVelocity = 0.0;
		double admittance = 0.0;
		double displacement = 0.0; // m, before the next force sample
	};
}
