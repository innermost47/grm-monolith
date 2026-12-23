// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleSoundButton.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../style/MenuPlace.h"

ModuleSoundButton::ModuleSoundButton(UiContext &context, int m)
	: IconButton(ui::IconId::moduleSounds, "Sounds of this module. Its place, its keys, its scale and what plays it stay as they are."), ui(context), module(m),
	  mine(context, *this, context.processor.getModuleSounds().files(), "sound", instrument::MODULE_NAMES[m])
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "sounds");
	const auto &sounds = ui.processor.getModuleSounds();
	mine.onSave = [this, &sounds](const juce::String &name) { return sounds.save(name, instrument::ModuleSounds::capture(ui.state, module)); };
	mine.onTake = [this, &sounds](const juce::String &name) { return take(sounds.read(name), name); };
	mine.called = [this] { return ui.processor.instrumentNames().given(module, ui.modules.of(module).instrumentId()); };
	onClick = [this] { menu().showMenuAsync(ui::menuOptions(*this)); };
}

juce::PopupMenu ModuleSoundButton::menu()
{
	juce::PopupMenu all;
	mine.addTo(all);
	all.addSectionHeader("Factory");
	const juce::Component::SafePointer<ModuleSoundButton> self(this);
	for (const auto &sound : instrument::ModuleSounds::factory())
		all.addItem(juce::String(sound.name), [self, &sound] { if (self) self->take(sound, {}); });
	return all;
}

bool ModuleSoundButton::take(const std::optional<instrument::ModuleSound> &sound, const juce::String &called)
{
	if (sound)
		ui.processor.edits().changeSound([&]
		{
			instrument::ModuleSounds::apply(ui.state, ui.processor.knobRests(), module, *sound);
			ui.processor.nameInstrument(module, {called, ui.modules.of(module).instrumentId()});
		});
	return sound.has_value();
}
