// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/SwitchRow.h"

int SwitchRow::widest(const Switches &switches)
{
	int most = 1;
	for (const auto *one : switches)
		most = juce::jmax(most, one->preferredWidth());
	return most;
}

bool SwitchRow::onOneLine(const Switches &switches, int width)
{
	int across = -BETWEEN;
	for (const auto *one : switches)
		across += one->preferredWidth() + BETWEEN;
	return across <= width;
}

int SwitchRow::columns(const Switches &switches, int width) { return juce::jmax(1, (width + BETWEEN) / (widest(switches) + BETWEEN)); }

int SwitchRow::height(const Switches &switches, int width)
{
	if (switches.empty())
		return 0;
	const int each = columns(switches, width), count = static_cast<int>(switches.size());
	return LINE * (onOneLine(switches, width) ? 1 : (count + each - 1) / each);
}

void SwitchRow::lay(const Switches &switches, juce::Rectangle<int> area)
{
	const bool line = onOneLine(switches, area.getWidth());
	const int each = line ? static_cast<int>(switches.size()) : columns(switches, area.getWidth());
	int index = 0, x = area.getX();
	for (auto *one : switches)
	{
		const int column = index % each, width = line ? one->preferredWidth() : (area.getWidth() + BETWEEN) / each - BETWEEN;
		if (column == 0)
			x = area.getX();
		one->setBounds(x, area.getY() + index / each * LINE, width, LINE);
		x += width + BETWEEN;
		++index;
	}
}
