// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// One thing a gesture moves: a knob of a module, or the pace or the reach of another gesture.
	struct GestureRoute
	{
		int module = 0;
		int target = LfoNone;
		double amount = 1.0; // -1 to 1, of the reach of the gesture
	};
}
