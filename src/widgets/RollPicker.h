// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "RollCard.h"
#include "UiContext.h"

// Over the roll: what can play the track, one card each.
class RollPicker final : public juce::Component
{
public:
	RollPicker();
	void open(const UiContext &ui, int track);
	std::function<void(instrument::RollKind)> onPick;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	std::vector<std::unique_ptr<RollCard>> cards;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RollPicker)
};
