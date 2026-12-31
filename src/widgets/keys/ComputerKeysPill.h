// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/MenuPill.h"
#include "widgets/shell/UiContext.h"

// Where the letters of the computer play and how hard, or who has them for now. Its menu does what their own keys do, for the hand that
// does not know them yet. Only in the Standalone.
class ComputerKeysPill final : public juce::Component, private FrameClock::Listener
{
public:
	explicit ComputerKeysPill(UiContext &context, const juce::String &name = "computer_keys");
	~ComputerKeysPill() override;

	MenuPill &getPill() { return pill; }
	juce::PopupMenu choices();
	void resized() override { pill.setBounds(getLocalBounds()); }

private:
	void frame(double elapsedSeconds) override;
	void refresh();

	UiContext &ui;
	MenuPill pill;
	int version = -1;
	const char *owner = nullptr;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComputerKeysPill)
};
