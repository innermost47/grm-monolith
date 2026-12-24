// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How thick a string is, in m: what bends, and what the air meets, its winding included.
	struct WireGauge
	{
		double core = 0.0, whole = 0.0;
		bool wound() const { return whole > core; }
	};
}
