// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>

// What a brush leaves on the sheet, as paths to be filled. A seed is a place, never a time: what is still keeps its ink still.
class BrushStroke
{
public:
	// A curve written with a broad nib: full strokes and hairlines as the pen turns, pointed where it lands and leaves.
	// `width`: of a full stroke, px. The points are evenly spread.
	static juce::Path along(const std::vector<juce::Point<float>> &points, float width);
	static juce::Path along(const juce::Path &curve, float width);
	// The same nib around a closed shape.
	static juce::Path around(const juce::Path &shape, float width);
	// One straight stroke, pressed where it lands and lighter where it leaves.
	static juce::Path line(juce::Point<float> from, juce::Point<float> to, float width);
	// The same stroke where the hand presses more or less, and does not go straight. `centres` and `widths` are evenly spread, two at least.
	static juce::Path ribbon(const std::vector<juce::Point<float>> &centres, const std::vector<float> &widths);
	// The brush put down once: nearly round.
	static juce::Path drop(juce::Point<float> centre, float radius, int seed = 0);
};
