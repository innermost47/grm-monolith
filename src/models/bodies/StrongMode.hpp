// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::light
{
	// One of the modes that a body is best known by.
	struct StrongMode
	{
		double ratio, level; // to the lowest of them; 0 to 1
		int pitch;			 // of the PITCHES
	};
}
