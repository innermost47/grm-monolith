// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/shell/UiContext.h"

// The key notes are drawn at random in: its root, then its scale and mode. The whole sequencer has one, so that the tracks go together.
class KeyChoice final : public juce::Component, private FrameClock::Listener
{
public:
	KeyChoice(UiContext &context, const juce::String &prefix);
	~KeyChoice() override;

	void take(int root, int scale);
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void showRoots();
	void showScales();
	juce::String notesOf(int scale) const; // by their names

	UiContext &ui;
	instrument::SequencerData &data;
	MenuPill root, scale;
	int shownRoot = -1, shownScale = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyChoice)
};
