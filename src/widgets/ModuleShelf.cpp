// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleShelf.h"
#include "../PluginProcessor.h"
#include "../core/ModuleSounds.h"

using instrument::ModuleSounds;

namespace
{
	constexpr int INIT = -1; // among those of the factory
}

std::vector<instrument::SoundEntry> ModuleShelf::entries() const
{
	std::vector<instrument::SoundEntry> all{{ModuleSounds::initial().name, ModuleSounds::initial().category, false, INIT}};
	const auto &factory = ModuleSounds::factory();
	for (std::size_t i = 0; i < factory.size(); ++i)
		all.push_back({factory[i].name, factory[i].category, false, static_cast<int>(i)});
	const auto &library = ui.processor.getModuleSounds().files();
	for (const auto &name : library.names())
		all.push_back({name, library.category(name), true, 0});
	return all;
}

juce::String ModuleShelf::proposed() const { return ui.processor.instrumentNames().given(module, ui.modules.of(module).instrumentId()); }

SoundShelf::Selection ModuleShelf::selection() const
{
	const auto id = ui.modules.of(module).instrumentId();
	const auto names = ui.processor.instrumentNames().of(module);
	juce::String name;
	bool mine = false;
	if (id.isNotEmpty() && names.librarySound.instrument == id)
	{
		name = names.librarySound.name;
		mine = names.personal;
	}
	else if (id.isNotEmpty())
	{
		// Templates and older sessions have no source. Match the sound, never just the body.
		const auto sound = ModuleSounds::capture(ui.state, module);
		const auto &factory = ModuleSounds::factory();
		const auto found = std::find_if(factory.begin(), factory.end(), [&](const auto &item) { return item.matches(sound); });
		if (ModuleSounds::initial().matches(sound))
			name = ModuleSounds::initial().name;
		else if (found != factory.end())
			name = found->name;
		else if (names.instrument.instrument == id)
		{
			name = names.instrument.name;
			mine = true;
		}
	}
	return [name, mine](const instrument::SoundEntry &entry) { return entry.mine == mine && entry.name == name; };
}

bool ModuleShelf::take(const instrument::SoundEntry &entry)
{
	const auto &sounds = ui.processor.getModuleSounds();
	const auto sound = entry.mine ? sounds.read(entry.name) : std::make_optional(entry.index == INIT ? ModuleSounds::initial() : ModuleSounds::factory()[static_cast<std::size_t>(entry.index)]);
	if (!sound)
		return false;
	ui.processor.edits().changeSound([&]
	{
		ModuleSounds::apply(ui.state, ui.processor.knobRests(), module, *sound);
		// The user's own name goes on the instrument; the factory's is that of the instrument already.
		const auto id = ui.modules.of(module).instrumentId();
		ui.processor.nameInstrument(module, {entry.mine ? entry.name : juce::String(), id}, entry.name);
	}, 1u << module);
	return true;
}

bool ModuleShelf::holds(const juce::String &name) const { return ui.processor.getModuleSounds().files().exists(name); }
bool ModuleShelf::save(const juce::String &name, const juce::String &category) { return ui.processor.getModuleSounds().save(name, ModuleSounds::capture(ui.state, module), category); }
bool ModuleShelf::rename(const juce::String &name, const juce::String &to) { return ui.processor.getModuleSounds().files().rename(name, to); }
bool ModuleShelf::move(const juce::String &name, const juce::String &category) { return ui.processor.getModuleSounds().files().setCategory(name, category); }
bool ModuleShelf::remove(const juce::String &name) { return ui.processor.getModuleSounds().files().remove(name); }
