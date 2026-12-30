// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::damper
{
	// Lehtonen et al., JASA 126, EL53–54, C1. All three distances in mm.
	constexpr double WIRE = 1573.0, START = 192.0, END = 290.0;
	constexpr int LAST_DAMPED = 87; // E-flat 6, small grand convention, Timbre and Orchestration Resource
	constexpr int SWITCH = 64;
	constexpr int FULL = 127;
	constexpr int CONTROLLER = 64;
	constexpr bool holds(double lift) { return lift >= static_cast<double>(SWITCH) / FULL; } // from 0, up, to 1, down
	// Undispersed estimate over 88 keys gives 1574 orders below 2500 Hz.
	constexpr int PASSIVE_CAPACITY = 1600;
}
