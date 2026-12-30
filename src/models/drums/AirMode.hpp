// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// One mode of a drum whose head and air move together, of modal mass that of the head: how much of each circle of the
	// head it carries, and what leaves its two ends.
	struct AirMode
	{
		static constexpr int CIRCLES = 12;
		double hz = 0.0;
		std::array<double, CIRCLES> head{};
		double outflow = 0.0; // m^2, volume the whole drum pushes out per metre
		double skin = 0.0;	  // 0..1, share of its energy that is in the head
		double radiated = 0.0; // 1/s, the sound's own share of its decay
	};
}
