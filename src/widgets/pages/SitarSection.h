// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A sitar seen from the side: the three layers of its strings, over and under the frets, and their two bridges.
class SitarSection final : public juce::Component
{
public:
	SitarSection() { setInterceptsMouseClicks(false, false); }
	void paint(juce::Graphics &g) override;
};
