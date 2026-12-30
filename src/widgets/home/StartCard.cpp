// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/StartCard.h"
#include "models/window/ui.hpp"

StartCard::StartCard(const instrument::ProjectStart &from) : juce::Button(from.name), start(from)
{
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	setTooltip(juce::String("A new project: ") + from.tells);
}

void StartCard::paintButton(juce::Graphics &g, bool over, bool down)
{
	const auto &p = ui::palette();
	auto area = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.charcoalLight).brighter(down ? 0.2f : over ? 0.1f : 0.0f));
	g.fillRoundedRectangle(area, 20.0f);
	auto text = getLocalBounds().reduced(16, 14);
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText(start.name, text.removeFromTop(24), juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.setFont(juce::FontOptions(14.0f));
	g.drawFittedText(start.tells, text, juce::Justification::topLeft, 2);
}
