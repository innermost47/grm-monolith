// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/ClipAct.hpp"
#include "widgets/shell/IconButton.h"

// Select, copy, cut, paste and duplicate: one set of buttons for the steps and for every roll, after the name of the track they act on.
class ClipTools final : public juce::Component
{
public:
	ClipTools();
	static int widthFor(int side);

	std::function<void(instrument::ClipAct)> onAct;
	std::function<void(bool)> onFrame; // a drag selects, or writes
	void allow(bool work, bool canPaste); // nothing to copy where a tanpura plays by itself
	void showTrack(int module);
	int getTrack() const { return track; }

	void paint(juce::Graphics &g) override;

	void resized() override;

private:
	int track = 0;
	IconButton frame, copy, cut, paste, duplicate;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClipTools)
};
