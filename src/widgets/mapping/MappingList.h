// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/mapping/MappingCard.h"

// Every control that moves something, one card each, written again when a link comes or goes.
class MappingList final : public juce::Component
{
public:
	explicit MappingList(UiContext &context);

	void follow(double elapsedSeconds);
	void reveal(const instrument::MappingTarget &target); // brings what moves it in sight
	bool isEmpty() const { return cards.empty(); }
	void forgetAll();
	std::function<void(const instrument::MappingTarget &)> onPoint;
	std::function<void(int control)> onReplace;

	void resized() override;

private:
	void rewrite(const std::vector<instrument::MappingLink> &table);
	void stack();
	void show(juce::Component &part);

	UiContext &ui;
	juce::Viewport window;
	juce::Component stacked;
	std::vector<std::unique_ptr<MappingCard>> cards;
	std::vector<instrument::MappingLink> shown;
	int version = -1; // of what the modules are
	unsigned times = 0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MappingList)
};
