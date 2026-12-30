// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/gestures/GestureSlot.h"

// The eight gestures of a module: their numbers, those that move something in the colour of the module, and the chosen one.
class GestureTabs final : public juce::Component, private FrameClock::Listener
{
public:
	GestureTabs(UiContext &context, int module, GestureSlot::Layout layout);
	~GestureTabs() override;

	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void show(int slot);

	UiContext &ui;
	const int module;
	const GestureSlot::Layout layout;
	std::vector<std::unique_ptr<juce::TextButton>> numbers;
	std::unique_ptr<GestureSlot> slot;
	int shown = -1, aimed = -1;
};
