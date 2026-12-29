// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What an ear made of one listening window.
	struct HeardMoment
	{
		float level = 0.0f;  // effort of the whole sound, 0 to 1
		float stroke = 0.0f; // effort of an attack that starts here, 0 without one
		float growth = 0.0f; // the same attack, once it has finished rising
		float colour = 0.0f; // from the darkest (-1) to the brightest (1) this source has been
	};
}
