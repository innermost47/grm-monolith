// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/mapping/LampCard.h"

// The controllers that can be told something, and how each lights its pads.
class LampList final : public juce::Component
{
public:
	explicit LampList(UiContext &context);

	void follow(); // at every frame: one may be plugged in
	bool isEmpty() const { return cards.empty(); }
	void resized() override;

private:
	juce::StringArray lit() const;
	void stack();
	UiContext &ui;
	juce::Viewport window;
	juce::Component stacked;
	std::vector<std::unique_ptr<LampCard>> cards;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LampList)
};
