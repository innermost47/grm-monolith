// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ModuleSounds.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/projects/FactoryShelves.hpp"
#include "core/gestures/GestureConstants.hpp"
#include "core/modules/InstrumentKnobs.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/PresetManager.h"
#include "core/projects/PresetState.h"
#include "core/rolls/SoundRolls.h"
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_TAG = "MODULE_SOUND";

		// A module of an ensemble stands with its own kind.
		std::string shelfOf(const ModuleSound &sound, const juce::String &category)
		{
			if (category != factoryShelves::TOGETHER)
				return category.toStdString();
			return static_cast<int>(sound.values.at("geom")) == GEOM_MEMBRANE ? factoryShelves::DRUMS : factoryShelves::STRINGS;
		}

		// A gesture that reaches another module is between the two of them, as sympathy is: it stays behind.
		void leaveOthers(ModuleSound &sound, int module)
		{
			for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				for (int route = 0; route < gestures::ROUTES; ++route)
				{
					const auto value = [&, prefix = ParameterRegistry::lfoPrefix("", slot)](const char *base) -> float & { return sound.values[prefix + gestures::routeId(base, route)]; };
					auto &to = value(gestures::MODULE_ID);
					if (gestures::moduleOf(static_cast<int>(std::lround(to)), module) != module)
					{
						value(gestures::TARGET_ID) = static_cast<float>(LfoNone);
						value(gestures::AMOUNT_ID) = 1.0f;
					}
					to = static_cast<float>(gestures::OWN);
				}
		}
	}

	ModuleSounds::ModuleSounds(juce::File folder, PresetLibrary::Removal removal) : library(std::move(folder), removal) {}

	ModuleSound ModuleSounds::extract(const SavedParameters &parameters, int module)
	{
		ModuleSound sound;
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		for (const auto &suffix : InstrumentKnobs::library())
			if (const auto *param = parameters.find(prefix + juce::String(suffix)))
				sound.values[suffix] = static_cast<float>(param->getDoubleAttribute(APVTS_PARAM_VALUE));
		leaveOthers(sound, module);
		sound.roll = SoundRolls::read(parameters.element(), module);
		return sound;
	}

	const std::vector<ModuleSound> &ModuleSounds::factory()
	{
		static const auto all = []
		{
			std::vector<ModuleSound> sounds;
			for (const auto &preset : PresetManager::shelves())
			{
				const auto saved = PresetManager::factorySound(preset.name);
				if (saved == nullptr)
					continue;
				const SavedParameters parameters(*saved);
				std::vector<ModuleSound> found;
				for (int module = 0; module < NUM_MODULES; ++module)
				{
					const juce::String prefix(ParameterRegistry::modulePrefix(module));
					const auto on = static_cast<float>(parameters.value(prefix + power::ID, 1.0));
					// Most of them are silent: they are left before their hundreds of knobs are read.
					if (power::soundingBody(on, static_cast<int>(parameters.value(prefix + "geom", GEOM_OFF))) == GEOM_OFF)
						continue;
					if (auto sound = extract(parameters, module); std::find(found.begin(), found.end(), sound) == found.end())
						found.push_back(std::move(sound));
				}
				const auto title = PresetManager::titleOf(preset.name).toStdString();
				for (std::size_t i = 0; i < found.size(); ++i)
				{
					const auto named = [&](const ModuleSound &one)
					{
						return ModuleInstrument::name([&one](const std::string &suffix)
						{
							const auto value = one.values.find(suffix);
							return value != one.values.end() ? value->second : 0.0f;
						});
					};
					const auto instrument = named(found[i]);
					const auto alike = [&](const ModuleSound &other) { return named(other) == instrument; };
					const auto before = std::count_if(found.begin(), found.begin() + static_cast<std::ptrdiff_t>(i), alike);
					found[i].name = found.size() == 1 || (instrument == title && before == 0) ? title : title + ": " + instrument + (before > 0 ? " " + std::to_string(before + 1) : std::string());
					found[i].category = shelfOf(found[i], preset.category);
				}
				sounds.insert(sounds.end(), found.begin(), found.end());
			}
			return sounds;
		}();
		return all;
	}

	const ModuleSound &ModuleSounds::initial()
	{
		static const auto plain = []
		{
			ModuleSound sound;
			sound.name = PresetManager::INIT_NAME;
			sound.category = factoryShelves::START;
			const std::string prefix(ParameterRegistry::modulePrefix(0)); // the first one sounds, whatever the module
			const auto &carried = InstrumentKnobs::library();
			const std::set<std::string> wanted(carried.begin(), carried.end());
			for (const auto &def : ParameterRegistry::definitions())
				if (def.id.rfind(prefix, 0) == 0 && wanted.count(def.id.substr(prefix.size())) != 0)
					sound.values[def.id.substr(prefix.size())] = def.defaultValue;
			return sound;
		}();
		return plain;
	}

	std::optional<ModuleSound> ModuleSounds::ofPreset(const juce::String &title, int module)
	{
		for (const auto &name : PresetManager::factoryNames())
			if (PresetManager::titleOf(name) == title)
				if (const auto saved = PresetManager::factorySound(name))
					return extract(SavedParameters(*saved), module);
		return std::nullopt;
	}

	ModuleSound ModuleSounds::capture(const State &state, int module)
	{
		ModuleSound sound;
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		for (const auto &suffix : InstrumentKnobs::library())
			sound.values[suffix] = state.getRawParameterValue(prefix + juce::String(suffix))->load();
		leaveOthers(sound, module);
		return sound;
	}

	void ModuleSounds::apply(State &state, KnobRests &rests, int module, const ModuleSound &sound)
	{
		const KnobWriter knobs(state, ParameterRegistry::modulePrefix(module), &rests);
		// A thread to a body that was not there was never heard: it must not wake up with this one and make the others ring.
		if (juce::roundToInt(state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(module)) + "geom")->load()) == GEOM_OFF)
			for (int other = 0; other < NUM_MODULES; ++other)
				if (other != module)
					KnobWriter(state, {}, &rests).place(ParameterRegistry::couplingId(module, other), 0.0);
		for (const auto &[suffix, value] : sound.values)
			if (InstrumentKnobs::carries(suffix))
				knobs.place(juce::String(suffix), value);
		knobs.place(power::ID, 1.0); // it is chosen to be heard
	}

	std::unique_ptr<juce::XmlElement> ModuleSounds::toXml(const ModuleSound &sound)
	{
		// As a preset holds its first module, so that an older sound is brought up to date the same way.
		auto parameters = std::make_unique<juce::XmlElement>(FILE_TAG);
		const juce::String prefix(ParameterRegistry::modulePrefix(0));
		for (const auto &[suffix, value] : sound.values)
		{
			auto *param = parameters->createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, prefix + juce::String(suffix));
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(value));
		}
		if (sound.roll)
			SoundRolls::write(*parameters, 0, *sound.roll);
		return parameters;
	}

	std::optional<ModuleSound> ModuleSounds::fromXml(juce::XmlElement &saved)
	{
		if (!saved.hasTagName(FILE_TAG))
			return std::nullopt;
		PresetState::upgrade(saved);
		return extract(SavedParameters(saved), 0);
	}

	bool ModuleSounds::save(const juce::String &name, const ModuleSound &sound, const juce::String &category) const { return library.write(name, *toXml(sound), category); }

	std::optional<ModuleSound> ModuleSounds::read(const juce::String &name) const
	{
		const auto saved = library.read(name);
		auto sound = saved != nullptr ? fromXml(*saved) : std::nullopt;
		if (sound)
			sound->name = PresetLibrary::legalName(name).toStdString();
		return sound;
	}
}
