// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/RollPicker.h"
#include <algorithm>
#include "models/window/ui.hpp"
#include "widgets/rolls/RollChoice.h"

namespace { constexpr int CARD = 264, WIDEST = 400, LEAST = 150, TALLEST = 330, SHORTEST = 190, GAP = 12, PAD = 10, LOW_PAD = 2; }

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

void RollPicker::offer(const UiContext &ui, int track)
{
	for (int i = 0; i < static_cast<int>(cards.size()); ++i)
	{
		auto &card = *cards[static_cast<std::size_t>(i)];
		const auto *refusal = RollChoice::refusal(ui, track, static_cast<instrument::RollKind>(i));
		card.show(ui::moduleColour(track), false, refusal);
		card.setVisible(*refusal == 0);
	}
	alone = true;
	resized();
}

int RollPicker::count() const
{
	return static_cast<int>(std::count_if(cards.begin(), cards.end(), [](const auto &card) { return card->isVisible(); }));
}

bool RollPicker::fits(juce::Rectangle<int> area) const
{
	return stands(area) || (area.getHeight() >= RollCard::LOWEST + 2 * LOW_PAD && area.getWidth() - 2 * LOW_PAD + GAP >= count() * (RollCard::NARROWEST + GAP));
}

bool RollPicker::stands(juce::Rectangle<int> area) const
{
	return area.getHeight() >= SHORTEST + 2 * PAD && area.getWidth() - 2 * PAD + GAP >= count() * (LEAST + GAP);
}

void RollPicker::paint(juce::Graphics &g)
{
	if (!alone) // over a roll
		g.fillAll(juce::Colour(ui::palette().charcoal));
}

void RollPicker::resized()
{
	auto area = getLocalBounds().reduced(alone && !stands(getLocalBounds()) ? LOW_PAD : PAD);
	area = area.withHeight(juce::jmin(area.getHeight(), TALLEST));
	const int width = juce::jmin(alone ? WIDEST : CARD, (area.getWidth() + GAP) / juce::jmax(1, count()) - GAP);
	for (auto &card : cards)
	{
		if (!card->isVisible())
			continue;
		card->setBounds(area.removeFromLeft(width));
		area.removeFromLeft(GAP);
	}
}
