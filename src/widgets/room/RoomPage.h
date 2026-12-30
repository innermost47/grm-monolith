// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/shell/IconButton.h"
#include "widgets/modules/InstrumentName.h"
#include "widgets/bodies/ListensPanel.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/knobs/ParamValue.h"
#include "widgets/room/RoomKeyLayoutMenu.h"
#include "widgets/room/RoomKeySettings.h"
#include "widgets/room/RoomKeyView.h"
#include "widgets/room/RoomModeWatcher.h"
#include "widgets/room/RoomPlan.h"
#include "widgets/room/RoomZoom.h"
#include "widgets/knobs/Segments.h"

// The room: its walls, where each module stands in it, and how the keys move them. All at once when there is room, else one
// subject at a time.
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
	void layWalls(juce::Rectangle<int> area);
	void layPlace(juce::Rectangle<int> area);
	void layKeys(juce::Rectangle<int> area);
	void layPanel();

	UiContext &ui;
	unsigned labels = 0;
	RoomPlan plan;
	RoomZoom closer;
	ParamSwitch power, keyed;
	ParamMenu walls, floor, ceiling;
	ParamKnob size, furnish, depth, phase;
	RoomKeyView keys;
	RoomKeyLayoutMenu layouts;
	Segments subjects;
	bool folded = false; // one subject at a time
	InstrumentName instrument;
	std::unique_ptr<ParamValue> pan, distance;
	std::unique_ptr<RoomKeySettings> curve;
	std::unique_ptr<ListensPanel> listens;
	std::unique_ptr<RoomModeWatcher> mode;
	juce::Rectangle<int> panel, wallsTitle, placeTitle, keysTitle, curveTitle;
	int module = -1;
};
