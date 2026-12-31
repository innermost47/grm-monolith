// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/IconWell.h"
#include <algorithm>

namespace
{
	constexpr int CELL = 22, RIM = 3, MOST = 3; // px, and how many stand in one column
}

bool IconWell::offer(std::vector<ui::ChoiceButton> offered)
{
	const auto same = [](const ui::ChoiceButton &a, const ui::ChoiceButton &b) { return a.value == b.value && a.tip == b.tip; };
	if (std::equal(choices.begin(), choices.end(), offered.begin(), offered.end(), same))
		return false;
	choices = std::move(offered);
	buttons.clear();
	for (const auto &choice : choices)
	{
		auto one = std::make_unique<IconButton>(choice.icon, choice.tip);
		one->setName(getName() + "_" + juce::String(choice.value));
		one->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
		one->setColour(juce::TextButton::buttonOnColourId, lit);
		one->setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		one->onClick = [this, value = choice.value]
		{
			if (onChoose && !juce::ModifierKeys::currentModifiers.isPopupMenu())
				onChoose(value);
		};
		addAndMakeVisible(*one);
		buttons.push_back(std::move(one));
	}
	resized();
	return true;
}

void IconWell::light(int value)
{
	shown = value;
	for (std::size_t i = 0; i < buttons.size(); ++i)
		buttons[i]->setToggleState(choices[i].value == shown, juce::dontSendNotification);
}

IconButton *IconWell::button(int value) const
{
	for (std::size_t i = 0; i < buttons.size(); ++i)
		if (choices[i].value == value)
			return buttons[i].get();
	return nullptr;
}

int IconWell::rowsIn(int height) const
{
	const int count = static_cast<int>(choices.size()), columns = (count + MOST - 1) / MOST;
	return columns > 0 ? juce::jlimit(0, (count + columns - 1) / columns, (height - 2 * RIM) / CELL) : 0; // four of them make a square
}

int IconWell::widthIn(int height) const
{
	const int rows = rowsIn(height), count = static_cast<int>(choices.size());
	return rows > 0 ? (count + rows - 1) / rows * CELL + 2 * RIM : 0;
}

int IconWell::heightIn(int height) const
{
	const int rows = rowsIn(height);
	return rows > 0 ? rows * CELL + 2 * RIM : 0;
}

void IconWell::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), CELL * 0.5f + RIM);
}

void IconWell::resized()
{
	const int rows = juce::jmax(1, rowsIn(getHeight()));
	for (int i = 0; i < static_cast<int>(buttons.size()); ++i)
		buttons[static_cast<std::size_t>(i)]->setBounds(RIM + i / rows * CELL, RIM + i % rows * CELL, CELL, CELL);
}
