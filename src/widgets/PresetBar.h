// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../core/PresetManager.h"
#include "../models/ui.hpp"

// Preset selector: Init and the user's own presets, and Save.
class PresetBar : public juce::Component
{
public:
	explicit PresetBar(instrument::PresetManager &manager);

	void resized() override;
	void paint(juce::Graphics &g) override;

private:
	void refresh();
	void choose();
	void askNameAndSave();

	instrument::PresetManager &presets;
	juce::ComboBox selector;
	juce::TextButton saveButton{"SAVE"};
	std::unique_ptr<juce::AlertWindow> saveDialog;
	ui::Palette palette;
};
