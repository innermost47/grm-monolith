// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/rolls/RollKind.hpp"

// What a way of writing looks like, in small.
class RollSketch
{
public:
	static void draw(juce::Graphics &g, juce::Rectangle<float> area, instrument::RollKind kind, juce::Colour ink);

private:
	static void steps(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
	static void piano(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
	static void drone(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
	static void voice(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
	static void flute(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
	static void strings(juce::Graphics &g, juce::Rectangle<float> area, juce::Colour ink);
};
