// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/gestures/LfoTarget.hpp"

// The knobs of a player's mouth, one per organ (MouthGesture), in the order of their LFO targets.
namespace instrument::mouth
{
	struct Organ { const char *id, *name, *meaning; };
	constexpr const char *PREFIX = "mouth_";
	constexpr Organ ORGANS[] = {{"mouth_jaw", "Jaw", "jaw"}, {"mouth_tongue", "Tongue", "tongue"}, {"mouth_height", "Height", "tongue-height"},
		{"mouth_lips", "Lips", "lips"}, {"mouth_larynx", "Larynx", "larynx"}, {"mouth_velum", "Velum", "velum"}};
	constexpr int COUNT = sizeof(ORGANS) / sizeof(*ORGANS);
	static_assert(LfoJaw + COUNT == LfoVelum + 1);
	constexpr const Organ &of(int target) { return ORGANS[target - LfoJaw]; }
	constexpr bool isOrgan(int target) { return target >= LfoJaw && target < LfoJaw + COUNT; }
}
