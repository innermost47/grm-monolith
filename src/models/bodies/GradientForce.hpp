// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A contact force over one step of an implicit scheme and its derivative in the next penetration (N/m).
	struct GradientForce
	{
		double force = 0.0;
		double slope = 0.0;
	};
}
