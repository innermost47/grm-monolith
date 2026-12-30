// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamIcon.h"

ParamIcon::ParamIcon(UiContext &context, const juce::String &parameterId, juce::Colour colour, ui::IconId icon, const juce::String &tip)
	: ParamControl(context, parameterId, colour), button(icon, tip, IconButton::Behaviour::toggle), link(context.state, parameterId, button)
{
	button.setName(parameterId);
	button.setColour(juce::TextButton::buttonOnColourId, colour);
	button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	addAndMakeVisible(button);
	adopt(button);
	button.setTooltip(tip);
}
