// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "BodyMotion.h"

// A module as a halo around its small body. Its gestures turn around it, each where it stands in its cycle, as large as it
// reaches.
class HaloView final : public juce::Component, private FrameClock::Listener
{
public:
	HaloView(UiContext &context, int module);
	~HaloView() override;
	void paint(juce::Graphics &g) override;
	void mouseUp(const juce::MouseEvent &e) override;
	std::function<void()> onClick;

private:
	void frame(double elapsedSeconds) override;
	int gestures() const; // how many are at work

	UiContext &ui;
	const int module;
	BodyMotion motion;
	int turning = 0;
};
