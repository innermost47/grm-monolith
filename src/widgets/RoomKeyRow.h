// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../core/CoreConstants.hpp"
#include "../core/RoomKeyConstants.hpp"
#include "../models/RoomKeyShape.hpp"
#include "../models/ui.hpp"

// How one module moves with the keys: its curve and its own phase.
class RoomKeyRow final : public juce::Component
{
public:
	RoomKeyRow(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const juce::String &module, juce::Colour colour)
		: phaseLink(state, prefix + instrument::roomkeys::PHASE_ID, phase),
		  curveWatch(*state.getParameter(prefix + instrument::roomkeys::CURVE_ID), [this](float value)
			{ phase.setEnabled(value < instrument::RoomKeyLowNear); }) // only a zone can move along the keyboard
	{
		const auto id = prefix + instrument::roomkeys::CURVE_ID;
		name.setText(module, juce::dontSendNotification);
		name.setColour(juce::Label::textColourId, colour);
		curve.setName(module + " Curve");
		curve.addItemList(state.getParameter(id)->getAllValueStrings(), 1);
		curveLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, id, curve);
		phase.setName(module + " Phase");
		phase.setSliderStyle(juce::Slider::LinearHorizontal);
		phase.setTextBoxStyle(juce::Slider::TextBoxRight, false, ui::Dimensions{}.meendValueWidth, ui::Dimensions{}.buttonHeight);
		phase.setColour(juce::Slider::trackColourId, colour);
		phase.setTooltip("Moves this module's zone along the keyboard, on top of the room's Phase");
		phase.textFromValueFunction = [](double value) { return juce::String(juce::roundToInt(value)) + juce::String::fromUTF8("\xc2\xb0"); };
		phase.updateText();
		phase.setDoubleClickReturnValue(true, 0.0);
		for (auto *part : std::initializer_list<juce::Component *>{&name, &curve, &phase})
			addAndMakeVisible(part);
		curveWatch.sendInitialUpdate();
	}

	void resized() override
	{
		const int gap = ui::Spacing{}.md;
		auto area = getLocalBounds();
		name.setBounds(area.removeFromLeft(area.getWidth() / 7));
		curve.setBounds(area.removeFromLeft(area.getWidth() * 2 / 5));
		area.removeFromLeft(gap);
		phase.setBounds(area);
	}

private:
	juce::Label name;
	juce::ComboBox curve;
	juce::Slider phase;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> curveLink;
	juce::AudioProcessorValueTreeState::SliderAttachment phaseLink;
	juce::ParameterAttachment curveWatch;
};
