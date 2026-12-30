// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/gestures/GestureMoveList.h"
#include "widgets/shell/Popover.h"

// What a gesture moves, chosen over all the modules: on one side the knobs of a module that are heard, and its gestures, as
// switches; on the other what the gesture holds, each by its own amount.
class GesturePicker final : public juce::Component, private FrameClock::Listener
{
public:
	GesturePicker(UiContext &context, int module, int slot);
	~GesturePicker() override;
	// Over the window, beside `from`: whoever opens it keeps it.
	static std::unique_ptr<Popover> open(UiContext &context, juce::Component &from, int module, int slot);

	std::function<void()> onDone;
	int getSlot() const { return slot; }

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 792, HEIGHT = 452;

private:
	struct Choice
	{
		int target;
		std::unique_ptr<juce::Button> button;
	};
	void frame(double elapsedSeconds) override;
	void show(int ofModule);
	void add(int target, std::unique_ptr<juce::Button> button);
	juce::String whyNot(int target, int owner, bool full) const;

	UiContext &ui;
	const int module, slot;
	instrument::GestureMoves moves;
	std::vector<std::unique_ptr<juce::TextButton>> tabs;
	std::vector<Choice> knobs, paces, reaches;
	GestureMoveList list;
	juce::TextButton done{"Done"};
	int shown = -1, names = -1;
	juce::Rectangle<int> grid, side;
};
