// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MixerKnob.h"

MixerKnob::MixerKnob(juce::AudioProcessorValueTreeState &apvts, const juce::String &id, const juce::String &shortName, juce::Colour colour)
	: parameterId(id), label("", shortName)
{
	knob.setColour(juce::Slider::rotarySliderFillColourId, colour);
	attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, parameterId, knob);
	addAndMakeVisible(knob);

	label.setFont(juce::FontOptions(8.5f, juce::Font::bold));
	label.setJustificationType(juce::Justification::centred);
	// Half a strip is about 22 px wide: no insets, and the name narrows rather than being cut to "P...".
	label.setBorderSize({});
	label.setMinimumHorizontalScale(0.5f);
	label.setColour(juce::Label::textColourId, colour.withAlpha(0.7f));
	label.setInterceptsMouseClicks(false, false);
	addAndMakeVisible(label);
}

void MixerKnob::resized()
{
	auto area = getLocalBounds();
	label.setBounds(area.removeFromBottom(LABEL_HEIGHT));
	area.removeFromBottom(GAP);
	knob.setBounds(area.withSizeKeepingCentre(KNOB_SIZE, KNOB_SIZE));
}
