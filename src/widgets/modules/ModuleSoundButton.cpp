// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleSoundButton.h"
#include "core/modules/ParameterRegistry.h"

ModuleSoundButton::ModuleSoundButton(UiContext &context, int module) : IconButton(ui::IconId::moduleSounds, "Sounds of this module: to choose, to save, to sort")
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "sounds");
	onClick = [this, &context, shelf = std::make_shared<ModuleShelf>(context, module)] { browser = SoundBrowser::open(*this, shelf, context.present); };
}
