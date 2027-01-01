// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollCard.h"
#include "models/window/ui.hpp"
#include "style/RollSketch.h"

namespace
{
	constexpr int PAD = 12, NAME = 26, TEXT = 54, BUTTON = 32, GAP = 6, ROOMY = 200;
	constexpr int LOW = 190, LOW_PAD = 8, LOW_NAME = 22, LOW_BUTTON = 26, FLAT = 76, LINE = 18, READABLE = 150, MOST_PICTURE = 130; // px: a card that lies down
	constexpr float CORNER = 14.0f;
	const instrument::RollInfo &info(instrument::RollKind kind) { return instrument::ROLLS[static_cast<std::size_t>(kind)]; }
}

RollCard::RollCard(instrument::RollKind which) : kind(which)
{
	setName(info(kind).name);
	take.setName(juce::String("Use ") + info(kind).name);
	take.onClick = [this] { if (onTake) onTake(); };
	addAndMakeVisible(take);
}

void RollCard::show(juce::Colour colour, bool taken, const char *refusal)
{
	ink = colour;
	const bool allowed = *refusal == 0;
	take.setButtonText(!allowed ? refusal : !taken ? "Use it" : kind == instrument::RollKind::Steps ? "Curves over them" : "In use");
	take.setEnabled(allowed);
	take.setToggleState(taken, juce::dontSendNotification);
	take.setColour(juce::TextButton::buttonOnColourId, ink);
	take.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	repaint();
}

void RollCard::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto card = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(card, CORNER);
	if (take.getToggleState())
	{
		g.setColour(ink);
		g.drawRoundedRectangle(card.reduced(0.75f), CORNER, 1.5f);
	}
	RollSketch::draw(g, picture.toFloat(), kind, ink);
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	g.drawText(info(kind).name, name, juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	if (text.isEmpty())
		return;
	g.drawFittedText(info(kind).description, text, juce::Justification::topLeft, juce::jlimit(1, 3, text.getHeight() / LINE), text.getWidth() >= ROOMY ? 1.0f : 0.0f); // a wide card never squeezes its letters
}

void RollCard::resized()
{
	if (getHeight() < LOW)
		return lieDown(getLocalBounds().reduced(LOW_PAD, getHeight() < FLAT ? 3 : LOW_PAD));
	auto area = getLocalBounds().reduced(PAD);
	take.setBounds(area.removeFromBottom(BUTTON));
	area.removeFromBottom(GAP);
	text = area.removeFromBottom(TEXT);
	name = area.removeFromBottom(NAME);
	area.removeFromBottom(GAP);
	picture = area;
}

void RollCard::lieDown(juce::Rectangle<int> area)
{
	picture = area.removeFromLeft(juce::jmin(MOST_PICTURE, area.getHeight() * 5 / 4, area.getWidth() * 2 / 5));
	area.removeFromLeft(LOW_PAD);
	take.setBounds(area.removeFromBottom(LOW_BUTTON));
	name = area.removeFromTop(LOW_NAME);
	area.removeFromBottom(juce::jmin(GAP, area.getHeight()));
	const int lines = juce::jmin(3, area.getHeight() / LINE);
	text = area.getWidth() >= READABLE && lines > 0 ? area.withHeight(lines * LINE) : juce::Rectangle<int>();
}
