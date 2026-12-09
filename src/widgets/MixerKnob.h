// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A small knob of a mixer strip, its short name under it, attached to one parameter.
class MixerKnob : public juce::Component
{
public:
	MixerKnob(juce::AudioProcessorValueTreeState &apvts, const juce::String &parameterId, const juce::String &shortName, juce::Colour colour);

	void resized() override;

	const juce::String &getParameterId() const { return parameterId; }
	juce::Slider &getSlider() { return knob; }

	static constexpr int KNOB_SIZE = 24;
	static constexpr int LABEL_HEIGHT = 12;
	static constexpr int GAP = 2;
	static constexpr int PREFERRED_HEIGHT = KNOB_SIZE + GAP + LABEL_HEIGHT;

private:
	juce::String parameterId;
	juce::Slider knob{juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox};
	juce::Label label;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};
