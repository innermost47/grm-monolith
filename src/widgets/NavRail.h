// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "UiContext.h"

// The bamboo rail on the left: which view is shown, and what is docked under it.
class NavRail final : public juce::Component
{
public:
	explicit NavRail(UiContext &context);
	~NavRail() override;

	std::function<void()> onDocks; // a dock was opened or closed
	void refresh();
	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 104;

private:
	class Item;
	UiContext &ui;
	std::vector<std::pair<instrument::MainView, std::unique_ptr<Item>>> views;
	std::vector<std::unique_ptr<Item>> docks;
	std::unique_ptr<Item> look, home;
};
