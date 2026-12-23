// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "HeadMap.h"
#include "PadGrid.h"
#include "PadSettings.h"

// The strokes of a drum, side by side: its pads, where they land on the head, and the settings of the one that is chosen.
class PadBoard final : public juce::Component, private FrameClock::Listener
{
public:
	PadBoard(UiContext &context, int module);
	~PadBoard() override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void choose(int pad);
	UiContext &ui;
	const DrumKit kit;
	PadGrid grid;
	HeadMap map;
	PadSettings settings;
	int chosen = -1;
	unsigned long long own = 0, others = 0; // what the pad and the rest were, last seen
	double settling = 0.0, since = 0.0; // s: until a change is heard, since the last one was
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadBoard)
};
