// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "GestureSlot.h"
#include "ModuleTabs.h"

// Who moves what: the players and their gestures, and the eight gestures of the chosen one.
class GesturesPage final : public juce::Component
{
public:
	explicit GesturesPage(UiContext &context);
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void show(int module);
	UiContext &ui;
	std::unique_ptr<juce::Component> circle;
	ModuleTabs tabs;
	std::unique_ptr<ModuleControlWatcher> watcher;
	std::vector<std::unique_ptr<GestureSlot>> slots;
	juce::Rectangle<int> list;
};
