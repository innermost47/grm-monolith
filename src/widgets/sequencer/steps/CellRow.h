// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// A band cut into equal cells, with the same space between them.
class CellRow
{
public:
	CellRow() = default;
	CellRow(juce::Rectangle<float> whole, int cells, float between) : area(whole), count(cells), gap(between) {}

	int size() const { return count; }
	juce::Rectangle<float> cell(int index) const
	{
		const float width = (area.getWidth() - gap * static_cast<float>(count - 1)) / static_cast<float>(count);
		return {area.getX() + static_cast<float>(index) * (width + gap), area.getY(), width, area.getHeight()};
	}
	int at(juce::Point<float> position) const // -1: none
	{
		for (int i = 0; i < count; ++i)
			if (cell(i).contains(position))
				return i;
		return -1;
	}

private:
	juce::Rectangle<float> area;
	int count = 0;
	float gap = 0.0f;
};
