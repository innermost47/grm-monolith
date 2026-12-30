// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/bodies/HeadMap.h"
#include "widgets/pads/PadEcho.h"
#include "widgets/pads/PadGrid.h"
#include "widgets/pads/PadSettings.h"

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
	const instrument::DrumKit kit;
	PadGrid grid;
	HeadMap map;
	PadSettings settings;
	PadEcho echo;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadBoard)
};
