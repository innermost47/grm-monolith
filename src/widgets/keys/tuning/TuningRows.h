// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>

// How a scale stands in its column: its name, its tonic, then its twelve notes, C at the bottom. The same for one module and for them all.
struct TuningRows
{
	static void place(juce::Rectangle<int> area, juce::Component &profile, juce::Component &tonic, const std::vector<juce::Component *> &notes); // from C
	static void markTonic(juce::Graphics &g, const juce::Component &note, juce::Colour colour, int seed);
	static juce::String cents(double commas);
	static juce::String tipOf(const juce::String &note);
};
