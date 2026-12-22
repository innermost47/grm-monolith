// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleSoundButton.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../style/MenuPlace.h"

ModuleSoundButton::ModuleSoundButton(UiContext &context, int m)
	: IconButton(ui::IconId::moduleSounds, "Sounds of this module. Its place, its keys and what plays it stay as they are."), ui(context), module(m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "sounds");
	onClick = [this] { menu().showMenuAsync(ui::menuOptions(*this)); };
}

juce::PopupMenu ModuleSoundButton::menu()
{
	juce::PopupMenu all, deletion;
	const juce::Component::SafePointer<ModuleSoundButton> self(this);
	all.addItem("Save this sound...", [self] { if (self) self->save(); });
	const auto mine = ui.processor.getModuleSounds().names();
	for (const auto &name : mine)
		deletion.addItem(name, [self, name] { if (self) self->remove(name); });
	if (!mine.isEmpty())
	{
		all.addSubMenu("Delete", deletion);
		all.addSectionHeader("Yours");
		for (const auto &name : mine)
			all.addItem(name, [self, name] { if (self) self->take(name, -1); });
	}
	all.addSectionHeader("Factory");
	const auto &factory = instrument::ModuleSounds::factory();
	for (int i = 0; i < static_cast<int>(factory.size()); ++i)
		all.addItem(juce::String(factory[static_cast<std::size_t>(i)].name), [self, i] { if (self) self->take({}, i); });
	return all;
}

void ModuleSoundButton::take(const juce::String &userName, int factoryIndex)
{
	const auto sound = factoryIndex >= 0 ? std::optional(instrument::ModuleSounds::factory()[static_cast<std::size_t>(factoryIndex)]) : ui.processor.getModuleSounds().read(userName);
	if (!sound)
		return tell("The sound \"" + userName + "\" could not be read.");
	ui.processor.edits().changeSound([this, &sound] { instrument::ModuleSounds::apply(ui.state, module, *sound); });
}

void ModuleSoundButton::save()
{
	auto shown = std::make_unique<Modal>("Save the sound of " + juce::String(instrument::MODULE_NAMES[module]));
	shown->setMessage("Name of the sound. A sound of the same name is replaced.");
	auto &field = shown->addTextField({});
	shown->addButton("Save", [self = juce::Component::SafePointer<ModuleSoundButton>(this), &field]
	{
		const auto name = field.getText();
		if (self == nullptr || instrument::PresetLibrary::legalName(name).isEmpty())
			return;
		if (!self->ui.processor.getModuleSounds().save(name, instrument::ModuleSounds::capture(self->ui.state, self->module)))
			self->tell("The sound could not be saved under \"" + name + "\".");
	});
	shown->addButton("Cancel");
	ui.present(std::move(shown));
}

void ModuleSoundButton::remove(const juce::String &name)
{
	auto shown = std::make_unique<Modal>("Delete a module sound");
	shown->setMessage("Delete \"" + name + "\"? It goes to the trash; the modules keep the sound they have.");
	shown->addButton("Delete", [self = juce::Component::SafePointer<ModuleSoundButton>(this), name]
	{
		if (self && !self->ui.processor.getModuleSounds().remove(name))
			self->tell("The sound \"" + name + "\" could not be deleted.");
	});
	shown->addButton("Cancel");
	ui.present(std::move(shown));
}

void ModuleSoundButton::tell(const juce::String &message)
{
	auto shown = std::make_unique<Modal>("Module sounds");
	shown->setMessage(message);
	shown->addButton("OK");
	ui.present(std::move(shown));
}
