// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A round button that records: what it does in its middle, a red square while it runs.
class RoundButton : public juce::Button
{
public:
	explicit RoundButton(const juce::String &name);

protected:
	virtual void drawHeart(juce::Graphics &g, juce::Rectangle<float> area) const = 0; // in the colour that is set

private:
	void paintButton(juce::Graphics &g, bool over, bool down) final;
};
