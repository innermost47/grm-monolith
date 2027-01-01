// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/LampList.h"
#include "PluginProcessor.h"
#include "core/midi/MidiRoutes.h"

namespace { constexpr int GAP = 8, BAR = 6; } // px

LampList::LampList(UiContext &context) : ui(context)
{
	setName("Lamp list");
	window.setViewedComponent(&stacked, false);
	window.setScrollBarsShown(true, false);
	window.setScrollBarThickness(BAR);
	window.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
	addAndMakeVisible(window);
	follow();
}

// Those that speak to the application and have somewhere to be answered.
juce::StringArray LampList::lit() const
{
	juce::StringArray names;
	if (const auto *alone = ui.processor.standalone())
		for (const auto &one : ui.processor.midiRoutes().plugged())
			if (alone->lights.hasLights(one.name))
				names.addIfNotAlreadyThere(one.name);
	return names;
}

void LampList::follow()
{
	const auto names = lit();
	if (names.size() != static_cast<int>(cards.size()) || !std::equal(cards.begin(), cards.end(), names.begin(), [](const auto &card, const auto &name) { return card->getDevice() == name; }))
	{
		cards.clear();
		for (const auto &name : names)
		{
			cards.push_back(std::make_unique<LampCard>(ui, name));
			stacked.addAndMakeVisible(*cards.back());
		}
		stack();
	}
	for (auto &card : cards)
		card->follow();
}

void LampList::stack()
{
	int y = 0;
	const int width = juce::jmax(1, getWidth() - BAR - 4);
	for (auto &card : cards)
	{
		card->setBounds(0, y, width, LampCard::HEIGHT);
		y += LampCard::HEIGHT + GAP;
	}
	stacked.setSize(width, juce::jmax(1, y));
}

void LampList::resized()
{
	window.setBounds(getLocalBounds());
	stack();
}
