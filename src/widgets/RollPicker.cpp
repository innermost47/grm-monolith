// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RollPicker.h"
#include "../models/ui.hpp"

namespace { constexpr int CARD = 264, TALLEST = 330, GAP = 12, PAD = 10; }

RollPicker::RollPicker()
{
	setName("Rolls");
	for (int kind = 0; kind < instrument::ROLL_KINDS; ++kind)
	{
		cards.push_back(std::make_unique<RollCard>(static_cast<instrument::RollKind>(kind)));
		cards.back()->onTake = [this, kind] { if (onPick) onPick(kind); };
		addAndMakeVisible(*cards.back());
	}
}

void RollPicker::open(juce::Colour ink, int taken)
{
	for (std::size_t i = 0; i < cards.size(); ++i)
		cards[i]->show(ink, static_cast<int>(i) == taken);
	setVisible(true);
	toFront(false);
}

void RollPicker::paint(juce::Graphics &g) { g.fillAll(juce::Colour(ui::palette().charcoal)); }

void RollPicker::resized()
{
	auto area = getLocalBounds().reduced(PAD);
	area = area.withHeight(juce::jmin(area.getHeight(), TALLEST));
	for (auto &card : cards)
	{
		card->setBounds(area.removeFromLeft(CARD));
		area.removeFromLeft(GAP);
	}
}
