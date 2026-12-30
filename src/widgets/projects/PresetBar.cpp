// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/projects/PresetBar.h"
#include "PluginProcessor.h"

namespace { constexpr const char *SHELF = "module-sounds.svg"; } // as on the button of a module: the same browser

PresetBar::PresetBar(UiContext &context)
	: ui(context), presets(context.processor.getPresetManager()), shelf(std::make_shared<TemplateShelf>(presets, context.processor.edits()))
{
	pill.setComponentID("presetSelector");
	pill.setTooltip("Templates: the sound of the four modules and their room, to start from. What is changed afterwards belongs to the project");
	pill.onClick = [this] { browser = SoundBrowser::open(pill, shelf, [this](std::unique_ptr<Modal> shown) { ui.present(std::move(shown)); }); };
	addAndMakeVisible(pill);
	frame(0.0);
	ui.frames.add(this);
}

PresetBar::~PresetBar() { ui.frames.remove(this); }

void PresetBar::frame(double)
{
	const auto name = presets.currentName();
	pill.setChoice(name.isEmpty() ? juce::String("Templates") : instrument::PresetManager::titleOf(name), SHELF);
}
