// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/DemoLine.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr float DISC = 40.0f, CORNER = 18.0f;
	constexpr int SOURCE = 18; // px, of its last line
}

DemoLine::DemoLine(const instrument::DemoSong &one) : juce::Button(one.name), song(one)
{
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	setTooltip("Puts this song in the window, sounds and notes. The artist can change anything in it: taken here again, it is as it was.");
}

void DemoLine::paintButton(juce::Graphics &g, bool over, bool down)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalLight).withAlpha(down ? 0.95f : over ? 0.8f : 0.45f));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), CORNER);
	auto line = getLocalBounds().reduced(16, 8);
	const auto disc = line.removeFromLeft(juce::roundToInt(DISC)).toFloat().withSizeKeepingCentre(DISC, DISC);
	g.setColour(juce::Colour(over ? p.goldLight : p.gold));
	g.fillEllipse(disc);
	juce::Path play;
	const auto c = disc.getCentre();
	play.addTriangle(c.x - 5.0f, c.y - 8.0f, c.x - 5.0f, c.y + 8.0f, c.x + 9.0f, c.y);
	g.setColour(juce::Colour(p.obsidian));
	g.fillPath(play);
	line.removeFromLeft(16);
	auto title = line.removeFromTop(22);
	const juce::Font bold{juce::FontOptions(16.0f, juce::Font::bold)};
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(bold);
	g.drawText(song.name, title.removeFromLeft(170), juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(14.0f));
	g.setColour(juce::Colour(p.gold));
	g.drawText(song.tells, title, juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.warmWhite).withAlpha(0.8f));
	const auto source = line.removeFromBottom(SOURCE);
	g.drawFittedText(song.look, line, juce::Justification::topLeft, 2, 1.0f);
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.15f));
	g.setFont(juce::FontOptions(12.5f, juce::Font::italic));
	g.drawFittedText(song.source, source, juce::Justification::centredLeft, 1, 0.8f);
}
