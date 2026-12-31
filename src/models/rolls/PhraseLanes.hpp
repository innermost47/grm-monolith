// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// The lanes of a phrase: the notes, a curve for each knob, by LfoTarget, then what a mouth does while it blows. The number right
	// after the knobs is the damper of the steps (StepCurves), which no phrase moves.
	constexpr int NOTE_LANE = LfoNone;
	constexpr int BREATH_LANE = LfoRateBase + 1, LIPS_LANE = BREATH_LANE + 1, PHRASE_LANES = LIPS_LANE + 1;
	constexpr int AIR_LANE = PHRASE_LANES; // the breaths, which are no curve (Phrase::breaths)
	using PhraseLanes = std::bitset<AIR_LANE + 1>;
	constexpr bool ofMouth(int lane) { return lane == BREATH_LANE || lane == LIPS_LANE; }
	constexpr bool hasCurve(int lane) { return (lane > NOTE_LANE && lane < LfoRateBase) || ofMouth(lane); }
}
