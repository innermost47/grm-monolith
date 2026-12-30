// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/visit/VisitCard.h"
#include "models/window/ui.hpp"
#include "style/TextWidth.h"
#include "style/Textures.h"

namespace
{
	constexpr int EDGE = 24, TITLE = 30, GAP = 12, HEAR = 36, DOTS = 24, BUTTONS = 40;
	constexpr float DOT = 7.0f, BETWEEN = 15.0f;
}

VisitCard::VisitCard()
{
	setName("Visit card");
	leave.setName("Leave the visit");
	next.setName("Next stop");
	const auto &p = ui::palette();
	next.setColour(juce::TextButton::buttonColourId, juce::Colour(p.gold));
	next.setColour(juce::TextButton::textColourOffId, juce::Colour(p.obsidian));
	// Each one is asked for when it is pressed: they are set after this.
	leave.onClick = [this] { onLeave(); };
	back.onClick = [this] { onBack(); };
	next.onClick = [this] { onNext(); };
	hear.onClick = [this] { onHear(); };
	for (auto *button : {&next, &back, &leave, &hear})
		addAndMakeVisible(button);
}

void VisitCard::say(Words said)
{
	words = std::move(said);
	leave.setButtonText(words.leave);
	next.setButtonText(words.next);
	back.setVisible(words.back);
	hear.setVisible(words.heard);
	setTitle(words.title);
	setDescription(words.text);
	resized();
	repaint();
}

juce::TextLayout VisitCard::textLayout() const
{
	juce::AttributedString text;
	text.setLineSpacing(3.0f);
	text.append(words.text, textFont(), juce::Colour(ui::palette().warmWhite).withAlpha(0.88f));
	juce::TextLayout layout;
	layout.createLayout(text, static_cast<float>(WIDTH - 2 * EDGE));
	return layout;
}

int VisitCard::heightNeeded() const
{
	return 2 * EDGE + TITLE + juce::roundToInt(std::ceil(textLayout().getHeight())) + GAP + (words.heard ? HEAR + GAP + 4 : 0) + DOTS + BUTTONS;
}

void VisitCard::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	Textures::fillPanel(g, getLocalBounds().toFloat(), juce::Colour(p.charcoal), Textures::getInstance().cloth(), 24.0f);
	auto area = getLocalBounds().reduced(EDGE);
	g.setColour(juce::Colour(p.gold));
	g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
	g.drawText(words.title, area.removeFromTop(TITLE), juce::Justification::topLeft);
	textLayout().draw(g, area.toFloat());
	area.removeFromBottom(BUTTONS);
	const auto dots = area.removeFromBottom(DOTS).toFloat();
	for (int i = 0; i < words.stops; ++i)
	{
		g.setColour(juce::Colour(i == words.stop ? p.gold : p.mediumGrey).withAlpha(i <= words.stop ? 1.0f : 0.4f));
		g.fillEllipse(dots.getX() + static_cast<float>(i) * BETWEEN, dots.getY(), DOT, DOT);
	}
}

void VisitCard::resized()
{
	auto area = getLocalBounds().reduced(EDGE);
	auto row = area.removeFromBottom(BUTTONS).withTrimmedTop(4);
	const auto widthOf = [](const juce::TextButton &button) { return ui::textWidth(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)), button.getButtonText()) + 34; };
	next.setBounds(row.removeFromRight(widthOf(next)));
	row.removeFromRight(8);
	if (back.isVisible())
		back.setBounds(row.removeFromRight(widthOf(back)));
	leave.setBounds(row.removeFromLeft(widthOf(leave)));
	area.removeFromBottom(DOTS + GAP);
	if (hear.isVisible())
		hear.setBounds(area.removeFromBottom(HEAR).removeFromLeft(widthOf(hear)));
}
