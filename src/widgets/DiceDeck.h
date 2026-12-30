// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "IconButton.h"
#include "UiContext.h"

// The dice of the whole sequencer: a throw on every track, and dice that throw by themselves every few bars.
class DiceDeck final : public juce::Component, private FrameClock::Listener
{
public:
	explicit DiceDeck(UiContext &context);
	~DiceDeck() override;

	std::function<void()> onThrow;
	static int widthFor(int side);
	void resized() override;

private:
	static constexpr int GAP = 6;
	void frame(double elapsedSeconds) override;
	void choosePace();
	// A menu of this deck, with MIDI Learn under it.
	void show(IconButton &button, int which, juce::PopupMenu menu, std::function<void(int)> act);

	UiContext &ui;
	instrument::SequencerData &data;
	IconButton dice, itself;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DiceDeck)
};
