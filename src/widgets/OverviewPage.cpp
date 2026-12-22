// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "OverviewPage.h"

namespace
{
	constexpr int GAP = 10, SIDE = 236, PER_ROW = 4;
}

OverviewPage::OverviewPage(UiContext &context) : sympathy(context), room(context)
{
	setName("Overview");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		cards.push_back(std::make_unique<ModuleCard>(context, m));
		addAndMakeVisible(*cards.back());
	}
	addAndMakeVisible(sympathy);
	addAndMakeVisible(room);
}

void OverviewPage::resized()
{
	auto area = getLocalBounds();
	auto side = area.removeFromRight(SIDE);
	area.removeFromRight(GAP);
	const int count = static_cast<int>(cards.size()), columns = juce::jmin(count, PER_ROW), rows = (count + columns - 1) / columns;
	const int width = (area.getWidth() - (columns - 1) * GAP) / columns, height = (area.getHeight() - (rows - 1) * GAP) / rows;
	for (int i = 0; i < count; ++i)
		cards[static_cast<std::size_t>(i)]->setBounds(area.getX() + (i % columns) * (width + GAP), area.getY() + (i / columns) * (height + GAP), width, height);
	sympathy.setBounds(side.removeFromTop((side.getHeight() - GAP) / 2));
	side.removeFromTop(GAP);
	room.setBounds(side);
}
