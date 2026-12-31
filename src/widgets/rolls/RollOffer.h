// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/rolls/RollPill.h"
#include "widgets/shell/UiContext.h"

// The rolls a track can be written in, laid on it until it has one. It is never in the way: beside them, the steps take a click as ever.
class RollOffer final : public juce::Component
{
public:
	RollOffer(UiContext &context, int track);

	static bool isDue(const UiContext &ui, int track); // it sounds, and nobody chose
	int place(juce::Rectangle<int> room); // at its left, as many names as fit; the px it takes
	RollPill *pill(instrument::RollKind kind) const;

private:
	UiContext &ui;
	const int track;
	std::vector<std::pair<instrument::RollKind, std::unique_ptr<RollPill>>> pills;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RollOffer)
};
