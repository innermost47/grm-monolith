// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How a musician holds the time, each from 0 to 1: strokes that come back to their places, strokes that float, a run too fast to be followed.
	struct Pulse
	{
		double clear = 0.0, floating = 0.0, running = 0.0;
	};
}
