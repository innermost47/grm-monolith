// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeTool.h"
#include "style/IconLibrary.h"

namespace
{
	constexpr int SIDE = 10, ICON = 15, GAP = 8, END = 14; // px
	juce::Font font() { return juce::FontOptions(ui::Typography{}.info, juce::Font::bold); }
}

int TakeTool::usualWidth() const { return SIDE + ICON + GAP + juce::GlyphArrangement::getStringWidthInt(font(), getName()) + END; }

void TakeTool::paintButton(juce::Graphics &g, bool over, bool down)
{
	getLookAndFeel().drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), over, down);
	const auto ink = findColour(juce::TextButton::textColourOffId).withMultipliedAlpha(isEnabled() ? 1.0f : 0.4f);
	const bool alone = getWidth() < usualWidth(); // no room for its name: its tip says it
	auto area = alone ? getLocalBounds().withSizeKeepingCentre(ICON, getHeight()) : getLocalBounds().withTrimmedLeft(SIDE);
	IconLibrary::getInstance().draw(g, icon, area.removeFromLeft(ICON).toFloat().withSizeKeepingCentre(static_cast<float>(ICON), static_cast<float>(ICON)), ink);
	if (alone)
		return;
	g.setColour(ink);
	g.setFont(font());
	g.drawText(getName(), area.withTrimmedLeft(GAP), juce::Justification::centredLeft, false);
}
