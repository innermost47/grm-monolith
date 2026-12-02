// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"

// An on/off parameter drawn as the bat-handle toggle of an analog synth: a chrome lever thrown left (off) or
// right (on) in a dark bezel, with a lamp lit in the accent colour when on.
class AnalogSwitch : public juce::Button
{
public:
	explicit AnalogSwitch(juce::Colour accentColour);

protected:
	void paintButton(juce::Graphics &g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
	void drawLamp(juce::Graphics &g, juce::Rectangle<float> area, bool lit) const;
	void drawLever(juce::Graphics &g, juce::Rectangle<float> bezel, bool on, bool highlighted) const;

	juce::Colour accent;
	ui::Palette palette;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogSwitch)
};
