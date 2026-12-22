// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/ShakeCadence.hpp"

namespace instrument::shaking
{
	constexpr const char *CADENCE_ID = "shake_sync";
	constexpr const char *CADENCES[] = {"Free, 6 a second", "1/4", "1/4 triplet", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32"};
	// Quarter notes from one shake to the next, 0 for the free hand.
	constexpr double QUARTERS[] = {0.0, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125};
	constexpr int CADENCE_COUNT = static_cast<int>(sizeof(QUARTERS) / sizeof(QUARTERS[0]));
	static_assert(sizeof(CADENCES) / sizeof(CADENCES[0]) == CADENCE_COUNT);

	inline ShakeCadence cadence(int choice, double ppq, double bpm)
	{
		if (choice <= 0 || choice >= CADENCE_COUNT || !(bpm > 0.0))
			return {};
		return {bpm / (60.0 * QUARTERS[choice]), ppq / QUARTERS[choice], true};
	}
}
