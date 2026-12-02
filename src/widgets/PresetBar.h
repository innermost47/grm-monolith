// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../core/PresetManager.h"
#include "../models/ui.hpp"
#include "IconButton.h"

// Preset selector: Init and the user's own presets, and Save.
class PresetBar : public juce::Component
{
public:
	explicit PresetBar(instrument::PresetManager &manager);

	void resized() override;

private:
	void refresh();
	void choose();
	void askNameAndSave();

	instrument::PresetManager &presets;
	juce::ComboBox selector;
	IconButton saveButton{ui::IconId::floppyDisk, "Save preset"};
	std::unique_ptr<juce::AlertWindow> saveDialog;
	static constexpr int SAVE_BUTTON_SIZE = 26;
	static constexpr int SELECTOR_WIDTH = 260;
	static constexpr int GAP = 6;
};
