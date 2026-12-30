// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One point of a gesture curve. The value is the knob's own travel, 0 to 1.
	struct GesturePoint
	{
		double time = 0.0; // quarter notes from the phrase's start
		float value = 0.0f;
		float bend = 0.0f; // shape of the way to the next point: -1 slow start, 0 straight, +1 fast start
		bool operator==(const GesturePoint &o) const { return time == o.time && value == o.value && bend == o.bend; }
	};
}
