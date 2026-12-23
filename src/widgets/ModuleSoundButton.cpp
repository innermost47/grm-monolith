// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleSoundButton.h"
#include "../core/ParameterRegistry.h"

ModuleSoundButton::ModuleSoundButton(UiContext &context, int module) : IconButton(ui::IconId::moduleSounds, "Sounds of this module: choose one, save yours, sort them")
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "sounds");
	onClick = [this, &context, shelf = std::make_shared<ModuleShelf>(context, module)] { browser = SoundBrowser::open(*this, shelf, context.present); };
}
