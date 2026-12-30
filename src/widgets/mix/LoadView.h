// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/engine/LoadReading.hpp"
#include "widgets/shell/UiContext.h"

// What the sound costs: the load of this instance, and the blocks that came too late. A click counts them anew.
class LoadView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit LoadView(UiContext &context);
	~LoadView() override;
	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &) override;

	static int width(); // of the largest figures it may show, side by side
	static constexpr double HEAVY = 0.7; // from here the sound is at risk

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	instrument::LoadReading shown;
	double age = 1.0;
};
