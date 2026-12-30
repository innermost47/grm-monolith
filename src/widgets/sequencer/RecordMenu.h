// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/shell/UiContext.h"

// Beside Rec: overdub, when to start replacing notes, and the grid.
class RecordMenu final : public juce::Component, private FrameClock::Listener
{
public:
	explicit RecordMenu(UiContext &context);
	~RecordMenu() override;

	enum Item { Overdub = 1, Grid, Rewrite }; // Rewrite + RewriteMode
	juce::PopupMenu choices() const;
	void take(int item);
	void resized() override { button.setBounds(getLocalBounds()); }

private:
	void frame(double elapsedSeconds) override;
	void open();

	UiContext &ui;
	IconButton button;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RecordMenu)
};
