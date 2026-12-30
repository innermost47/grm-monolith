// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/ShakeCadence.hpp"

namespace instrument::shaking
{
	constexpr const char *CADENCE_ID = "shake_sync";
	constexpr const char *CADENCES[] = {"Free, 6 a second", "1/4", "1/4 triplet", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32", "Once per note"};
	// Quarter notes from one shake to the next, 0 where the tempo has no say.
	constexpr double QUARTERS[] = {0.0, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0};
	constexpr int CADENCE_COUNT = static_cast<int>(sizeof(QUARTERS) / sizeof(QUARTERS[0]));
	static_assert(sizeof(CADENCES) / sizeof(CADENCES[0]) == CADENCE_COUNT);
	constexpr int ONCE = CADENCE_COUNT - 1;

	// One gesture of the hand: the stroke, then the weaker return of the wrist. No measure of this gesture was found:
	// every figure is an estimate. Each pair is a range, drawn again for every note.
	constexpr double STROKE_STRENGTH[] = {0.82, 1.0};
	constexpr double RETURN_STRENGTH[] = {0.25, 0.5}; // of the stroke
	constexpr double RETURN_SECONDS[] = {0.075, 0.12};
	constexpr double GESTURE_RISE_SECONDS[] = {0.004, 0.014}; // the grains do not all leave at once
	constexpr double STRUCK_RISE_SECONDS[] = {0.001, 0.003};

	inline ShakeCadence cadence(int choice, double ppq, double bpm)
	{
		if (choice == ONCE)
			return {ShakeCadence{}.hz, 0.0, false, true};
		if (choice <= 0 || choice >= CADENCE_COUNT || !(bpm > 0.0))
			return {};
		return {bpm / (60.0 * QUARTERS[choice]), ppq / QUARTERS[choice], true};
	}
}
