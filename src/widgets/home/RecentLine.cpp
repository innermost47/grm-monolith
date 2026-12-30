// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/RecentLine.h"
#include "models/window/ui.hpp"

RecentLine::RecentLine(instrument::RecentProject one) : juce::Button(one.file.getFileNameWithoutExtension()), project(std::move(one))
{
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	setTooltip(project.file.getFullPathName());
}

juce::String RecentLine::when(juce::Time opened, juce::Time now)
{
	const auto day = [](juce::Time t) { return juce::Time(t.getYear(), t.getMonth(), t.getDayOfMonth(), 12, 0); };
	const auto days = juce::roundToInt((day(now) - day(opened)).inDays());
	if (days <= 0)
		return "Today, " + opened.formatted("%H:%M");
	if (days == 1)
		return "Yesterday";
	return juce::String(opened.getDayOfMonth()) + " " + opened.getMonthName(false) + (opened.getYear() == now.getYear() ? juce::String() : " " + juce::String(opened.getYear()));
}

void RecentLine::paintButton(juce::Graphics &g, bool over, bool down)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalLight).withAlpha(down ? 0.9f : over ? 0.7f : 0.35f));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 18.0f);
	auto line = getLocalBounds().reduced(18, 0);
	for (int m = instrument::NUM_MODULES - 1; m >= 0; --m)
		if ((project.bodies >> m & 1u) != 0)
		{
			g.setColour(ui::moduleColour(m));
			g.fillEllipse(line.removeFromRight(14).toFloat().withSizeKeepingCentre(14.0f, 14.0f));
			line.removeFromRight(6);
		}
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
	g.drawText(getName(), line.removeFromLeft(240), juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(14.0f));
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	g.drawText(when(project.opened, juce::Time::getCurrentTime()), line.removeFromLeft(160), juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.warmWhite).withAlpha(0.8f));
	g.drawText(instrument::MAIN_VIEW_NAMES[static_cast<int>(project.view)], line, juce::Justification::centredLeft);
}
