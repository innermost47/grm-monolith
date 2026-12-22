// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ParamSwitch.h"

ParamSwitch::ParamSwitch(UiContext &context, const juce::String &parameterId, juce::Colour colour)
	: ParamControl(context, parameterId, colour), button(colour), link(context.state, parameterId, button)
{
	button.setName(parameterId);
	addAndMakeVisible(button);
	adopt(button);
}

juce::Rectangle<int> ParamSwitch::captionBounds() const
{
	if (stacked())
		return {0, getHeight() / 2 + LEVER_HEIGHT / 2 + 2, getWidth(), CAPTION_HEIGHT};
	return getLocalBounds().withTrimmedLeft(LEVER_WIDTH + GAP);
}

void ParamSwitch::resized()
{
	if (stacked())
		button.setBounds(juce::Rectangle<int>(LEVER_WIDTH, LEVER_HEIGHT).withCentre({getWidth() / 2, getHeight() / 2 - 6}));
	else
		button.setBounds(0, (getHeight() - LEVER_HEIGHT) / 2, LEVER_WIDTH, LEVER_HEIGHT);
}
