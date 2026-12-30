// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pads/PadEcho.h"
#include "widgets/pads/PadGrid.h"
#include "widgets/pads/PadKnobs.h"

// The strokes a step can play, and the blow of the one it plays: set here, a pad is set wherever it is played.
class StepPads final : public juce::Component, private FrameClock::Listener
{
public:
	StepPads(UiContext &context, int module, int pad);
	~StepPads() override;
	std::function<void(int pad)> onPick;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void choose(int pad);
	UiContext &ui;
	PadGrid grid;
	PadKnobs knobs;
	PadEcho echo;
	juce::TextButton built{"As built"};
	juce::Rectangle<int> title;
	int chosen = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepPads)
};
