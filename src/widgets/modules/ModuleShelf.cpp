// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleShelf.h"
#include "PluginProcessor.h"
#include "core/projects/FactoryShelves.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/modules/PlayerLinks.h"
#include "core/modules/PlayerSounds.h"
#include "core/modules/SungKeys.h"
#include "core/rolls/SoundRolls.h"

using instrument::ModuleSounds;
using instrument::PlayerSounds;
using instrument::SoundRolls;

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
	const auto &pairs = PlayerSounds::factory();
	for (std::size_t i = 0; i < pairs.size(); ++i)
		all.push_back({pairs[i].name, instrument::factoryShelves::BY_ONE, false, static_cast<int>(i), true});
	const auto &library = ui.processor.getModuleSounds().files();
	for (const auto &name : library.names())
		all.push_back({name, library.category(name), true, 0});
	const auto &several = ui.processor.getPlayerSounds().files();
	for (const auto &name : several.names())
	{
		const auto category = several.category(name);
		all.push_back({name, category.isEmpty() ? juce::String(instrument::factoryShelves::BY_ONE) : category, true, 0, true});
	}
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
	return [name, mine](const instrument::SoundEntry &entry) { return !entry.together && entry.mine == mine && entry.name == name; };
}

bool ModuleShelf::take(const instrument::SoundEntry &entry)
{
	if (entry.together)
		return takeTogether(entry);
	const auto &sounds = ui.processor.getModuleSounds();
	const auto sound = entry.mine ? sounds.read(entry.name) : std::make_optional(entry.index == INIT ? ModuleSounds::initial() : ModuleSounds::factory()[static_cast<std::size_t>(entry.index)]);
	if (!sound)
		return false;
	auto &edits = ui.processor.edits();
	edits.changeSoundAndRolls([&]
	{
		edits.changeSound([&]
		{
			const instrument::SungKeys keys(ui.state, ui.processor.knobRests(), ui.view);
			ModuleSounds::apply(ui.state, ui.processor.knobRests(), module, *sound);
			keys.settle(!entry.mine, 1u << module);
			// The user's own name goes on the instrument; the factory's is that of the instrument already.
			const auto id = ui.modules.of(module).instrumentId();
			ui.processor.nameInstrument(module, {entry.mine ? entry.name : juce::String(), id}, entry.name);
		}, 1u << module);
		SoundRolls::bring(ui.processor.getSequencerData(), module, sound->roll);
	});
	return true;
}

std::optional<instrument::PlayerSound> ModuleShelf::together(const instrument::SoundEntry &entry) const
{
	return entry.mine ? ui.processor.getPlayerSounds().read(entry.name) : std::make_optional(PlayerSounds::factory()[static_cast<std::size_t>(entry.index)]);
}

juce::String ModuleShelf::asks(const instrument::SoundEntry &entry) const
{
	const auto sound = entry.together ? together(entry) : std::nullopt;
	if (!sound)
		return {};
	const auto players = instrument::PlayerLinks(ui.state).read();
	juce::StringArray lost;
	for (const int place : PlayerSounds::placesFor(ui.state, module, sound->modules.size()))
		if (place != module && !players.together(module, place) && !PlayerSounds::isOff(ui.state, place))
			lost.add(juce::String(instrument::MODULE_NAMES[place]) + " (" + ui.modules.nameOf(place) + ")");
	return lost.isEmpty() ? juce::String()
						  : juce::String(static_cast<int>(sound->modules.size())) + " modules are needed, and none is free: " + lost.joinIntoString(" and ") + " would be replaced. What is written on the tracks stays.";
}

bool ModuleShelf::takeTogether(const instrument::SoundEntry &entry)
{
	const auto sound = together(entry);
	const auto places = sound ? PlayerSounds::placesFor(ui.state, module, sound->modules.size()) : std::vector<int>();
	if (places.empty())
		return false;
	unsigned taken = 0;
	for (const int place : places)
		taken |= 1u << place;
	auto &edits = ui.processor.edits();
	edits.changeSoundAndRolls([&]
	{
		edits.changeSound([&]
		{
			const instrument::SungKeys keys(ui.state, ui.processor.knobRests(), ui.view);
			PlayerSounds::apply(ui.state, ui.processor.knobRests(), places, *sound);
			keys.settle(!entry.mine, taken);
			for (const int place : places)
				ui.processor.nameInstrument(place, {{}, ui.modules.of(place).instrumentId()}, {});
		}, taken);
		for (std::size_t i = 0; i < places.size() && i < sound->modules.size(); ++i)
			SoundRolls::bring(ui.processor.getSequencerData(), places[i], sound->modules[i].roll);
	});
	return true;
}

juce::String ModuleShelf::keepingTogether() const { return instrument::PlayerLinks(ui.state).read().shares(module) ? juce::String("Save what the musician plays") : juce::String(); }

const instrument::PresetLibrary &ModuleShelf::fileOf(const juce::String &name) const
{
	const auto &several = ui.processor.getPlayerSounds().files();
	return several.exists(name) ? several : ui.processor.getModuleSounds().files();
}

// One name, one sound: what had it, of either kind, was agreed to be replaced.
bool ModuleShelf::save(const juce::String &name, const juce::String &category)
{
	const auto &several = ui.processor.getPlayerSounds().files();
	auto sound = ModuleSounds::capture(ui.state, module);
	sound.roll = SoundRolls::of(ui.processor.getSequencerData(), module);
	return ui.processor.getModuleSounds().save(name, sound, category) && (!several.exists(name) || several.remove(name));
}

bool ModuleShelf::saveTogether(const juce::String &name, const juce::String &category)
{
	const auto &alone = ui.processor.getModuleSounds().files();
	const auto hands = instrument::PlayerLinks(ui.state).read().handsOf(module);
	auto sound = PlayerSounds::capture(ui.state, hands);
	for (std::size_t m = 0, i = 0; m < instrument::NUM_MODULES && i < sound.modules.size(); ++m)
		if ((hands >> m & 1u) != 0)
			sound.modules[i++].roll = SoundRolls::of(ui.processor.getSequencerData(), static_cast<int>(m));
	return ui.processor.getPlayerSounds().save(name, sound, category) && (!alone.exists(name) || alone.remove(name));
}

bool ModuleShelf::holds(const juce::String &name) const { return fileOf(name).exists(name); }
bool ModuleShelf::rename(const juce::String &name, const juce::String &to) { return !holds(to) && fileOf(name).rename(name, to); }
bool ModuleShelf::move(const juce::String &name, const juce::String &category) { return fileOf(name).setCategory(name, category); }
bool ModuleShelf::remove(const juce::String &name) { return fileOf(name).remove(name); }
