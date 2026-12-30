// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeProjects.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int CARD = 92, GAP = 10, TITLE = 44, LINE = 56, FOOT = 40;
	constexpr int SHOWN = 5; // lines
}

HomeProjects::HomeProjects(ProjectFlow &projects) : flow(projects), asLeft(juce::Colour(ui::palette().gold))
{
	for (const auto &start : instrument::ProjectStarts::all())
	{
		starts.push_back(std::make_unique<StartCard>(start));
		starts.back()->onClick = [this, &start] { flow.start(start); };
		addAndMakeVisible(*starts.back());
	}
	for (const auto &project : flow.getProject().recent())
	{
		if (recent.size() == static_cast<std::size_t>(SHOWN))
			break;
		recent.push_back(std::make_unique<RecentLine>(project));
		recent.back()->onClick = [this, file = project.file] { flow.open(file); };
		addAndMakeVisible(*recent.back());
	}
	open.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::palette().warmWhite));
	open.setColour(juce::TextButton::textColourOffId, juce::Colour(ui::palette().obsidian));
	open.onClick = [this] { flow.open(); };
	addAndMakeVisible(open);
	asLeft.setName("Reopen as left");
	asLeft.setClickingTogglesState(true);
	asLeft.setToggleState(flow.getProject().keepsView(), juce::dontSendNotification);
	asLeft.onClick = [this] { flow.getProject().keepView(asLeft.getToggleState()); };
	addAndMakeVisible(asLeft);
}

void HomeProjects::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.gold));
	g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
	g.drawText("Recent projects", title, juce::Justification::centredLeft);
	g.setFont(juce::FontOptions(14.0f));
	g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
	if (recent.empty())
		g.drawText("None yet. Ctrl+S saves the one that is open.", empty, juce::Justification::centredLeft);
	g.setColour(juce::Colour(p.warmWhite));
	g.drawText("Reopen a project exactly as it was left: its view, what is docked, its zooms", leftText, juce::Justification::centredLeft);
}

void HomeProjects::resized()
{
	auto area = getLocalBounds();
	auto cards = area.removeFromTop(CARD);
	const int count = static_cast<int>(starts.size()), width = (cards.getWidth() - (count - 1) * GAP) / count;
	for (auto &card : starts)
	{
		card->setBounds(cards.removeFromLeft(width));
		cards.removeFromLeft(GAP);
	}
	area.removeFromTop(GAP);
	title = area.removeFromTop(TITLE);
	open.setBounds(title.removeFromRight(130).withSizeKeepingCentre(130, 38));
	area.removeFromTop(GAP / 2);
	auto foot = area.removeFromBottom(FOOT);
	asLeft.setBounds(foot.removeFromLeft(46).withSizeKeepingCentre(46, 24));
	leftText = foot.withTrimmedLeft(GAP);
	empty = area.withHeight(LINE);
	for (auto &line : recent)
	{
		line->setBounds(area.removeFromTop(LINE));
		area.removeFromTop(GAP - 2);
	}
}
