// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/MeendConstants.hpp"
#include "models/StringSet.hpp"
#include "models/Voicing.hpp"
#include "models/ui.hpp"

class MeendControl final : public juce::Component
{
public:
	MeendControl(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: layout(*state.getParameter(prefix + "string_set"), [this](float value)
			{ sitar = value == instrument::Sitar; refresh(); }),
		  voicing(*state.getParameter(prefix + "voicing"), [this](float value)
			{ connected = instrument::legato(static_cast<instrument::Voicing>(juce::roundToInt(value))); refresh(); }),
		  mode(state, prefix + instrument::meend::AUTO_ID, automatic),
		  time(state, prefix + instrument::meend::TIME_ID, duration)
	{
		automatic.setName("Auto Meend");
		automatic.setTooltip("Sitar legato: follow the spacing of keys on this string. Turn off to set the travel time.");
		automatic.onStateChange = [this] { refresh(); };
		duration.setName("Meend Time");
		duration.setSliderStyle(juce::Slider::LinearHorizontal);
		duration.setTextBoxStyle(juce::Slider::TextBoxRight, false, ui::Dimensions{}.meendValueWidth, ui::Dimensions{}.buttonHeight);
		duration.textFromValueFunction = [](double value) { return juce::String(juce::roundToInt(value)) + " ms"; };
		duration.updateText();
		addAndMakeVisible(automatic);
		addAndMakeVisible(duration);
		layout.sendInitialUpdate();
		voicing.sendInitialUpdate();
	}

	void resized() override
	{
		auto area = getLocalBounds();
		automatic.setBounds(area.removeFromLeft(area.getWidth() / 3));
		duration.setBounds(area);
	}

private:
	void refresh()
	{
		automatic.setEnabled(sitar && connected);
		duration.setEnabled(automatic.isEnabled() && !automatic.getToggleState());
	}

	bool sitar = false, connected = false;
	juce::ToggleButton automatic{"Auto Meend"};
	juce::Slider duration;
	juce::ParameterAttachment layout, voicing;
	juce::AudioProcessorValueTreeState::ButtonAttachment mode;
	juce::AudioProcessorValueTreeState::SliderAttachment time;
};
