// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/FrameClock.h"
#include "widgets/shell/MenuPill.h"
#include "models/midi/MidiDevice.hpp"
#include "widgets/shell/UiContext.h"

// The controllers a module listens to, one, several or every one. Only the Standalone tells them apart.
class ControllerMenu final : public juce::Component, private FrameClock::Listener
{
public:
	ControllerMenu(UiContext &context, int module);
	~ControllerMenu() override;

	MenuPill &getPill() { return pill; }
	juce::PopupMenu choices() const;
	void toggle(const juce::String &id); // listens to this one or not; an empty id: to every one

	void resized() override { pill.setBounds(getLocalBounds()); }

private:
	void frame(double elapsedSeconds) override;
	juce::Array<instrument::MidiDevice> offered() const; // those plugged in, and those chosen that are not
	void open();
	void refresh();
	static constexpr int EVERY = 1, FIRST = 2; // lines of the menu

	UiContext &ui;
	const int module;
	int version = -1;
	MenuPill pill;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ControllerMenu)
};
