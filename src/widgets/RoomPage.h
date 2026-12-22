// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "IconButton.h"
#include "ListensPanel.h"
#include "ParamKnob.h"
#include "ParamMenu.h"
#include "ParamSwitch.h"
#include "ParamValue.h"
#include "RoomKeyView.h"
#include "RoomModeWatcher.h"
#include "RoomPlan.h"

// The room: its walls, and where each module stands in it.
class RoomPage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit RoomPage(UiContext &context);
	~RoomPage() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void select(int module);

	UiContext &ui;
	RoomPlan plan;
	ParamSwitch power, keyed;
	ParamMenu walls, floor, ceiling;
	ParamKnob size, furnish, depth, phase;
	RoomKeyView keys;
	std::unique_ptr<ParamValue> pan, distance;
	std::unique_ptr<ListensPanel> listens;
	std::unique_ptr<RoomModeWatcher> mode;
	juce::Rectangle<int> panel;
	int module = -1;
};
