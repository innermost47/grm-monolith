// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "HeadMap.h"
#include "PadGrid.h"
#include "PadSettings.h"

// The strokes of a drum, side by side: its pads, where they land on the head, and the settings of the one that is chosen.
class PadBoard final : public juce::Component
{
public:
	PadBoard(UiContext &context, int module);
	void resized() override;

private:
	void choose(int pad);
	PadGrid grid;
	HeadMap map;
	PadSettings settings;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadBoard)
};
