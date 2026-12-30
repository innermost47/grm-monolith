// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A stroke that Feel adds: an open seed of gold, where a written one is full.
class LiveMark
{
public:
	static void paint(juce::Graphics &g, juce::Point<float> centre, float radius, float velocity);
};
