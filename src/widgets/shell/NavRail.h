// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/recording/RecordMark.h"
#include "widgets/shell/SideTip.h"
#include "widgets/shell/UiContext.h"

// The rail on the left: which view is shown, and what is docked under it.
class NavRail final : public juce::Component
{
public:
	explicit NavRail(UiContext &context);
	~NavRail() override;

	std::function<void()> onDocks; // a dock was opened or closed
	void refresh();
	void paint(juce::Graphics &g) override;
	void resized() override;
	void parentHierarchyChanged() override;

	static constexpr int WIDTH = 58;

private:
	class Item;
	UiContext &ui;
	std::vector<std::pair<instrument::MainView, std::unique_ptr<Item>>> views;
	std::vector<std::unique_ptr<Item>> docks;
	std::unique_ptr<Item> look, home;
	RecordMark mark; // on the mixer while it is closed: a take is being recorded
	SideTip tip;	 // over the view beside it
};
