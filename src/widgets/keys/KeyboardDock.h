// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/keys/ComputerKeysPill.h"
#include "widgets/shell/DockedPanel.h"
#include "widgets/keys/KeyRanges.h"
#include "widgets/keys/KeyRangeSettings.h"
#include "widgets/modules/ModuleTabs.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/keys/PianoKeys.h"
#include "widgets/room/RoomKeyLayoutMenu.h"
#include "widgets/room/RoomKeySettings.h"
#include "widgets/room/RoomKeyView.h"
#include "widgets/knobs/Segments.h"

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
	std::unique_ptr<ComputerKeysPill> computer; // in the Standalone
	PianoKeys keys;
	KeyRanges ranges;
	RoomKeyView distances;
	std::unique_ptr<KeyRangeSettings> range;
	std::unique_ptr<RoomKeySettings> distance;
	RoomModeWatcher mode;
	int shownModule = -1;
	bool shownDistance = false;
};
