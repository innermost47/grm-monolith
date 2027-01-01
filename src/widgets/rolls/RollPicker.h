// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/rolls/RollCard.h"
#include "widgets/shell/UiContext.h"

// What can play the track, one card each: over its roll, to change it, or in the place of its steps until it has one.
class RollPicker final : public juce::Component
{
public:
	RollPicker();
	void open(const UiContext &ui, int track);
	void offer(const UiContext &ui, int track); // nothing is chosen yet: those it can take, and no other
	bool fits(juce::Rectangle<int> area) const; // whether they can be read there, each picture beside its words if it is low
	bool stands(juce::Rectangle<int> area) const; // with each picture over its words
	std::function<void(instrument::RollKind)> onPick;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	int count() const; // of those that are there
	std::vector<std::unique_ptr<RollCard>> cards;
	bool alone = false; // they have the whole place
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RollPicker)
};
