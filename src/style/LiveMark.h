// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A stroke that Feel adds: an open seed of gold, where a written one is full.
class LiveMark
{
public:
	static void paint(juce::Graphics &g, juce::Point<float> centre, float radius, float velocity);
	// A written stroke whose force Feel has changed: a ring of gold, as large as the stroke would be if it were written so.
	static void accent(juce::Graphics &g, juce::Point<float> centre, float radius);
};
