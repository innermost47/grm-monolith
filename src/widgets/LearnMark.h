// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// Over the button that waits for its pad: a frame that blinks, and what to do. It lets the clicks through.
class LearnMark final : public juce::Component
{
public:
	LearnMark();
	void put(juce::Component &target, juce::Rectangle<int> area);
	void follow(bool waiting, bool lit); // at every frame: the button may move, or go
	void paint(juce::Graphics &g) override;

private:
	juce::Component::SafePointer<juce::Component> marked;
	juce::Rectangle<int> place, frame; // in the button; here
	bool bright = true;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LearnMark)
};
