// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>

// A note that its scale takes away from equal temperament: warm from above when it is higher, cold from below when it is lower, the more the
// further. Which side it comes from says it without the colours.
struct TuningTint
{
	static bool shows(float cents);
	static juce::Colour colour(float cents); // as strong as it is far
	static void wash(juce::Graphics &g, const juce::Path &shape, juce::Rectangle<float> row, float cents, float alpha = 1.0f); // `row`: from its top to its bottom
	static void wash(juce::Graphics &g, juce::Rectangle<float> key, float corner, float cents, float alpha = 1.0f);
	// Along a line that bends, its upper or its lower side.
	static void edge(juce::Graphics &g, const std::vector<juce::Point<float>> &centres, const std::vector<float> &widths, float cents, float alpha = 1.0f);
};
