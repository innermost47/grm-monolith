// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollPicker.h"
#include "models/window/ui.hpp"
#include "widgets/rolls/RollChoice.h"

namespace { constexpr int CARD = 264, TALLEST = 330, GAP = 12, PAD = 10; }

RollPicker::RollPicker()
{
	setName("Rolls");
	for (int kind = 0; kind < instrument::ROLL_KINDS; ++kind)
	{
		cards.push_back(std::make_unique<RollCard>(static_cast<instrument::RollKind>(kind)));
		cards.back()->onTake = [this, kind] { if (onPick) onPick(static_cast<instrument::RollKind>(kind)); };
		addAndMakeVisible(*cards.back());
	}
}

void RollPicker::open(const UiContext &ui, int track)
{
	const int taken = static_cast<int>(RollChoice::of(ui, track));
	for (int i = 0; i < static_cast<int>(cards.size()); ++i)
		cards[static_cast<std::size_t>(i)]->show(ui::moduleColour(track), i == taken, RollChoice::refusal(ui, track, static_cast<instrument::RollKind>(i)));
	setVisible(true);
	toFront(false);
}

void RollPicker::paint(juce::Graphics &g) { g.fillAll(juce::Colour(ui::palette().charcoal)); }

void RollPicker::resized()
{
	auto area = getLocalBounds().reduced(PAD);
	area = area.withHeight(juce::jmin(area.getHeight(), TALLEST));
	const int width = juce::jmin(CARD, (area.getWidth() + GAP) / instrument::ROLL_KINDS - GAP);
	for (auto &card : cards)
	{
		card->setBounds(area.removeFromLeft(width));
		area.removeFromLeft(GAP);
	}
}
