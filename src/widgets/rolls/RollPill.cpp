// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollPill.h"
#include "style/IconLibrary.h"
#include "style/Theme.hpp"

namespace
{
	constexpr int ICON = 14, EDGE = 8, GAP = 5; // px

	juce::Font lettering() { return juce::FontOptions(ui::Typography{}.regular); }
}

RollPill::RollPill(instrument::RollKind kind, juce::Colour colour) : juce::Button(instrument::rollInfo(kind).name), info(instrument::rollInfo(kind)), ink(colour)
{
	setTooltip(juce::String(info.name) + ". " + info.description);
}

int RollPill::widthFor(bool withName) const
{
	return 2 * EDGE + ICON + (withName ? GAP + juce::roundToInt(std::ceil(juce::GlyphArrangement::getStringWidth(lettering(), info.name))) : 0);
}

void RollPill::setNamed(bool wanted)
{
	if (std::exchange(named, wanted) != wanted)
		repaint();
}

void RollPill::paintButton(juce::Graphics &g, bool highlighted, bool down)
{
	const auto &p = ui::palette();
	const auto shape = getLocalBounds().toFloat();
	g.setColour(highlighted || down ? ink : juce::Colour(p.obsidian));
	g.fillRoundedRectangle(shape, 0.5f * shape.getHeight());
	const auto said = juce::Colour(highlighted || down ? p.obsidian : p.warmWhite);
	auto area = getLocalBounds().reduced(EDGE, 0);
	IconLibrary::getInstance().draw(g, info.icon, area.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat(), said);
	if (!named)
		return;
	g.setColour(said);
	g.setFont(lettering());
	g.drawText(info.name, area.withTrimmedLeft(GAP), juce::Justification::centredLeft, false);
}
