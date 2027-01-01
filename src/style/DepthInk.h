// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include <cmath>

namespace ui
{
	// How much is seen of what a gesture sets moving: nothing at no depth, all of it at full depth. By the root, for a light one is already heard.
	inline float depthInk(double depth) { return std::sqrt(juce::jlimit(0.0f, 1.0f, static_cast<float>(std::abs(depth)))); }
}
