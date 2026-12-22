// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../core/NoteDelayConstants.hpp"
#include "../core/TouchConstants.hpp"
#include "../models/ui.hpp"

// When a module answers its keys, on one row: as they go down or come back up, how long after, and whether soft
// notes come later.
class KeyTimingControl final : public juce::Component
{
public:
	KeyTimingControl(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: timeLink(state, prefix + instrument::notedelay::TIME_ID, time),
		  softerLink(state, prefix + instrument::notedelay::SOFTER_ID, softer)
	{
		const auto id = prefix + instrument::touch::TRIGGER_ID;
		trigger.setName(state.getParameter(id)->getName(128));
		trigger.setTooltip("Play the module as the key goes down, or as it comes back up");
		trigger.addItemList(state.getParameter(id)->getAllValueStrings(), 1);
		triggerLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, id, trigger);
		time.setName("Note Delay");
		time.setSliderStyle(juce::Slider::LinearHorizontal);
		time.setTextBoxStyle(juce::Slider::TextBoxRight, false, ui::Dimensions{}.meendValueWidth, ui::Dimensions{}.buttonHeight);
		time.setTooltip("How long after the key this module answers. The sequencer keeps its own timing.");
		time.textFromValueFunction = [](double ms) { return juce::String(juce::roundToInt(ms)) + " ms"; };
		time.updateText();
		time.setDoubleClickReturnValue(true, 0.0);
		softer.setName("Softer Is Later");
		softer.setTooltip("The softer the key, the longer the delay: none at full velocity");
		for (auto *part : std::initializer_list<juce::Component *>{&trigger, &time, &softer})
			addAndMakeVisible(part);
	}

	void resized() override
	{
		const int gap = ui::Spacing{}.md;
		auto area = getLocalBounds();
		trigger.setBounds(area.removeFromLeft((area.getWidth() - 3 * gap) / 4)); // under the first menu of KeyboardOptions
		area.removeFromLeft(gap);
		softer.setBounds(area.removeFromRight(area.getWidth() * 2 / 5));
		area.removeFromRight(gap);
		time.setBounds(area);
	}

private:
	juce::ComboBox trigger;
	juce::Slider time;
	juce::ToggleButton softer{"Softer is later"};
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> triggerLink;
	juce::AudioProcessorValueTreeState::SliderAttachment timeLink;
	juce::AudioProcessorValueTreeState::ButtonAttachment softerLink;
};
