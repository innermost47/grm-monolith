// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamSwitch.h"
#include "style/TextWidth.h"

ParamSwitch::ParamSwitch(UiContext &context, const juce::String &parameterId, juce::Colour colour)
	: ParamControl(context, parameterId, colour), button(colour), link(context.state, parameterId, button)
{
	button.setName(parameterId);
	addAndMakeVisible(button);
	adopt(button);
}

int ParamSwitch::preferredWidth() const
{
	if (getCaption().isEmpty())
		return LEVER_WIDTH;
	const juce::Font font{juce::FontOptions(ui::Typography{}.regular)};
	return LEVER_WIDTH + GAP + ui::textWidth(font, getCaption()) + 1;
}

void ParamSwitch::resized() { button.setBounds(0, (getHeight() - LEVER_HEIGHT) / 2, LEVER_WIDTH, LEVER_HEIGHT); }
