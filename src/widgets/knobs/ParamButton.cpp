// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamButton.h"

ParamButton::ParamButton(UiContext &context, const juce::String &parameterId, juce::Colour colour, const juce::String &off, const juce::String &on)
	: ParamControl(context, parameterId, colour), button(off)
{
	button.setName(parameterId);
	button.setClickingTogglesState(true);
	button.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().obsidian).withAlpha(0.6f));
	button.setColour(juce::TextButton::buttonOnColourId, colour);
	if (on.isNotEmpty())
		button.onStateChange = [this, off, on] { button.setButtonText(button.getToggleState() ? on : off); };
	link = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(context.state, parameterId, button);
	addAndMakeVisible(button);
	adopt(button);
}
