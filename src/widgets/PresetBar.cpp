// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PresetBar.h"

namespace { constexpr const char *SHELF = "module-sounds.svg"; } // as on the button of a module: the same browser

PresetBar::PresetBar(instrument::PresetManager &manager, instrument::EditHistory &history, bool standalone, SoundBrowser::Present shows)
	: presets(manager), shelf(std::make_shared<TemplateShelf>(manager, history)), present(std::move(shows)), showEdits(standalone)
{
	pill.setComponentID("presetSelector");
	pill.setTooltip("Templates: the sound of the four modules and their room. Choose one, save yours, sort them.");
	pill.onClick = [this] { browser = SoundBrowser::open(pill, shelf, present); };
	addAndMakeVisible(pill);
	refresh();
}

void PresetBar::refresh()
{
	const auto name = presets.currentName();
	pill.setChoice((name.isEmpty() ? juce::String("Templates") : instrument::PresetManager::titleOf(name)) + (showEdits && presets.isDirty() ? " *" : ""), SHELF);
}
