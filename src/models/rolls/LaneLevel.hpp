// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A height of a curve that means something: where a pipe climbs to its next register.
	struct LaneLevel
	{
		float travel = 0.0f;
		const char *name = ""; // of what lies above it, up to the next one
		bool rest = false;	   // where the lane stands when nothing is written
	};
}
