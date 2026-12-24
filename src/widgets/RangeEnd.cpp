// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RangeEnd.h"

RangeEnd::RangeEnd(UiContext &context, const juce::String &parameterId, juce::Colour colour)
	: ParamControl(context, parameterId, colour), link(context.state, parameterId, slider)
{
	slider.setName(parameterId);
	slider.setSliderStyle(juce::Slider::LinearVertical);
	slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
	slider.setAlpha(0.0f);
	slider.setSliderSnapsToMousePosition(false); // a click never makes it jump
	slider.textFromValueFunction = [](double value) { return juce::String(juce::roundToInt(100.0 * value)) + " %"; };
	slider.updateText();
	tellWhileDragged(slider);
	returnToRest(slider);
	addAndMakeVisible(slider);
	adopt(slider);
}

void RangeEnd::resized()
{
	slider.setBounds(getLocalBounds());
	slider.setMouseDragSensitivity(juce::jmax(1, getHeight())); // the end stays under the hand
}
