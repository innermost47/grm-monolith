// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "RoomPlan.h"

// The room at a glance, in Overview: its picture, its size and walls, and the way to the Stage.
class RoomCard final : public juce::Component, private FrameClock::Listener
{
public:
	explicit RoomCard(UiContext &context);
	~RoomCard() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	RoomPlan plan;
	juce::TextButton stage{"Open Stage"};
	juce::String text;
};
