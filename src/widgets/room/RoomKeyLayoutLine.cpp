// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomKeyLayoutLine.h"
#include "core/room/keys/RoomKeyDesign.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"
#include "style/TextWidth.h"
#include "widgets/keys/PianoLayout.h"

namespace
{
	constexpr int PICTURE = 92, EDGE = 10, TICK = 15, APART = 18; // px
	constexpr float STROKE = 1.6f, CORNER = 5.0f, INSET = 3.5f;
}

RoomKeyLayoutLine::RoomKeyLayoutLine(const instrument::RoomKeyLayout &shown, bool isTicked) : layout(shown), ticked(isTicked) {}

void RoomKeyLayoutLine::getIdealSize(int &width, int &height)
{
	const juce::Font font{juce::FontOptions(ui::Typography{}.regular)};
	width = 2 * EDGE + TICK + APART + PICTURE + ui::textWidth(font, juce::String(layout.name));
	height = ui::MENU_ROW;
}

void RoomKeyLayoutLine::paint(juce::Graphics &g)
{
	getLookAndFeel().drawPopupMenuItem(g, getLocalBounds(), false, true, isItemHighlighted(), ticked, false, juce::String(layout.name), {}, nullptr, nullptr);
	const auto well = getLocalBounds().withTrimmedRight(EDGE).removeFromRight(PICTURE).reduced(0, 4).toFloat();
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRoundedRectangle(well, CORNER);
	const auto plot = well.reduced(INSET);
	for (int m = instrument::NUM_MODULES; --m >= 0;)
	{
		const auto shape = layout.shape(m);
		juce::Path curve;
		for (int x = 0; x <= juce::roundToInt(plot.getWidth()); ++x)
		{
			const double key = PianoLayout::FIRST + (PianoLayout::LAST - PianoLayout::FIRST) * x / static_cast<double>(plot.getWidth());
			const juce::Point<float> point(plot.getX() + static_cast<float>(x), plot.getY() + plot.getHeight() * static_cast<float>(instrument::RoomKeyDesign::proximity(m, key, shape)));
			x == 0 ? curve.startNewSubPath(point) : curve.lineTo(point);
		}
		g.setColour(ui::moduleColour(m));
		g.strokePath(curve, juce::PathStrokeType(STROKE, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	}
}
