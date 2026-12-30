// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Captured at key-down. Lifting a key may come after a brush or scale change.
	struct PaintBrush
	{
		double step = 0.0; // zero outside Paint
		bool detached = false;
		int root = 0, scale = 0;
	};
}
