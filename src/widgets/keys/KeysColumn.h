// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/IconWell.h"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/shell/UiContext.h"

// What the keys are to a module, where its instrument leaves the choice: notes or pads on a head; holes, pipes or harmonics on a
// flute. The page of the instrument says the same.
class KeysColumn final : public juce::Component
{
public:
	KeysColumn(UiContext &context, ModuleControlWatcher &watcher, int module);
	void refresh();

	void resized() override { well.setBounds(getLocalBounds()); }
	void mouseDown(const juce::MouseEvent &e) override; // a right click on one of them

	const IconWell &icons() const { return well; }
	int getChoice() const { return well.getChoice(); }
	IconButton *button(int value) const { return well.button(value); }

private:
	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	IconWell well;
};
