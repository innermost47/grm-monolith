// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a string meets on its bridge.
	struct BridgeTop
	{
		bool jawari = false; // a gentle curve it wraps on as it swings
		int thread = 0;		 // where a cotton thread usually lies under it (bridge::THREAD_MM), 0 for none
	};
}
