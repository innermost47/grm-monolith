// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Coherent transverse coordinate for a currently unplayed course.
	struct PassiveMode
	{
		double cosine = 0.0, sine = 0.0, port = 0.0;
		double x = 0.0, v = 0.0;
	};
}
