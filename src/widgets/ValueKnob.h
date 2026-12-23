// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// A knob for what is not a parameter of the sound: its name, and its value under it. A double click gives back its rest.
class ValueKnob final : public juce::Component
{
public:
	ValueKnob(const juce::String &name, juce::NormalisableRange<double> range, double rest, std::function<juce::String(double)> text);

	void show(double value); // tells nobody
	std::function<void()> onGrab, onRelease;
	std::function<void(double)> onTurn;
	void setHelp(const juce::String &tip) { dial.setTooltip(tip); }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int LINE = 17; // px, the name then the value
	juce::Slider dial{juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ValueKnob)
};
