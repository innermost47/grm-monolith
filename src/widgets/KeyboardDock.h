// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "DockedPanel.h"
#include "KeyRanges.h"
#include "KeyRangeSettings.h"
#include "ModuleTabs.h"
#include "ParamSwitch.h"
#include "PianoKeys.h"
#include "RoomKeyLayoutMenu.h"
#include "RoomKeySettings.h"
#include "RoomKeyView.h"
#include "Segments.h"

// The keyboard under a view. Over its keys, either the part of it that plays each module, or how far each module stands for
// each key; beside them, the numbers of the chosen module, as long as there is room for them.
class KeyboardDock final : public DockedPanel, private FrameClock::Listener
{
public:
	explicit KeyboardDock(UiContext &context);
	~KeyboardDock() override;

	int leastHeight() const override;
	int usualHeight(int shared, int panels) const override;
	std::atomic<int> &chosenHeight() const override { return ui.view.keyboardHeight; }
	PianoKeys &getKeys() { return keys; }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void refresh(); // for another module, or another subject

	UiContext &ui;
	Segments subject;
	RoomKeyLayoutMenu layouts; // of the distances
	ModuleTabs letters;
	ParamSwitch moves; // the keys move the modules
	PianoKeys keys;
	KeyRanges ranges;
	RoomKeyView distances;
	std::unique_ptr<KeyRangeSettings> range;
	std::unique_ptr<RoomKeySettings> distance;
	RoomModeWatcher mode;
	int shownModule = -1;
	bool shownDistance = false;
};
