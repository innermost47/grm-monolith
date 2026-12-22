// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>

// A line written with a broad nib: full strokes and hairlines as the pen turns, pointed where it lands and leaves.
class BrushStroke
{
public:
	// `width`: of a full stroke, px. The path is meant to be filled.
	static juce::Path along(const std::vector<juce::Point<float>> &points, float width);
};
