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
#include "Segments.h"
#include "StageScene.h"

// The room and who stands where in it.
class StagePage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit StagePage(UiContext &context);
	~StagePage() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void select(int module);
	void showSeen();

	UiContext &ui;
	StageScene scene;
	RoomPlan plan;
	Segments seen;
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
