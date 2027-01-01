// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/bodies/BodyMotion.h"

// A module in a round light, which lives with its sound. Its gestures turn around it, each where it stands in its cycle, as large and
// as plain as it reaches: one without depth is not seen.
class ModuleDisc final : public juce::Component, private FrameClock::Listener
{
public:
	ModuleDisc(UiContext &context, int module);
	~ModuleDisc() override;
	void paint(juce::Graphics &g) override;
	void mouseUp(const juce::MouseEvent &e) override;
	std::function<void()> onClick;

private:
	void frame(double elapsedSeconds) override;
	int gestures() const; // how many are at work
	void paintGestures(juce::Graphics &g, juce::Point<float> centre, float radius) const;

	UiContext &ui;
	const int module;
	BodyMotion motion;
	int turning = 0;
};
