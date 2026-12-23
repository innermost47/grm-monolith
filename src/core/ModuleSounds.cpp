// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModuleSounds.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/FactoryShelves.hpp"
#include "core/GestureConstants.hpp"
#include "core/KeyRangeConstants.hpp"
#include "core/KnobWriter.h"
#include "core/MixerConstants.hpp"
#include "core/ModuleInstrument.h"
#include "core/ModulePower.hpp"
#include "core/ParameterRegistry.h"
#include "core/PresetManager.h"
#include "core/PresetState.h"
#include "core/RoomKeyConstants.hpp"
#include "core/TemperamentConstants.hpp"
#include "models/LfoTarget.hpp"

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

		// The suffixes a sound is made of, in the order of the registry.
		const std::vector<std::string> &suffixes()
		{
			static const auto all = []
			{
				std::vector<std::string> found;
				const auto prefix = ParameterRegistry::modulePrefix(0);
				for (const auto &def : ParameterRegistry::definitions())
					if (!def.session && def.id.rfind(prefix, 0) == 0 && ModuleSounds::carries(def.id.substr(prefix.size())))
						found.push_back(def.id.substr(prefix.size()));
				return found;
			}();
			return all;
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

	bool ModuleSounds::carries(const std::string &suffix)
	{
		static const std::string stays[] = {"pan", "distance", "out_mix", STEM_ROOM_ID, "keyboard", SEQ_ROUTE_ID, power::ID, mixer::MUTE_ID, mixer::SOLO_ID,
											keyrange::LOW_ID, keyrange::HIGH_ID, keyrange::OCTAVE_ID};
		return !temperament::isScale(suffix) && !roomkeys::isCurve(suffix) && std::find(std::begin(stays), std::end(stays), suffix) == std::end(stays);
	}

	ModuleSound ModuleSounds::extract(const SavedParameters &parameters, int module)
	{
		ModuleSound sound;
		const juce::String prefix(ParameterRegistry::modulePrefix(module));
		for (const auto &suffix : suffixes())
			if (const auto *param = parameters.find(prefix + juce::String(suffix)))
				sound.values[suffix] = static_cast<float>(param->getDoubleAttribute(APVTS_PARAM_VALUE));
		leaveOthers(sound, module);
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
					const auto on = static_cast<float>(parameters.value(juce::String(ParameterRegistry::modulePrefix(module)) + power::ID, 1.0));
					auto sound = extract(parameters, module);
					const bool heard = power::soundingBody(on, static_cast<int>(sound.values["geom"])) != GEOM_OFF;
					if (heard && std::find(found.begin(), found.end(), sound) == found.end())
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
		for (const auto &suffix : suffixes())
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
			if (carries(suffix))
				knobs.place(juce::String(suffix), value);
		knobs.place(power::ID, 1.0); // it is chosen to be heard
	}

	bool ModuleSounds::save(const juce::String &name, const ModuleSound &sound, const juce::String &category) const
	{
		// As a preset holds its first module, so that an older sound is brought up to date the same way.
		juce::XmlElement parameters(FILE_TAG);
		const juce::String prefix(ParameterRegistry::modulePrefix(0));
		for (const auto &[suffix, value] : sound.values)
		{
			auto *param = parameters.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, prefix + juce::String(suffix));
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(value));
		}
		return library.write(name, parameters, category);
	}

	std::optional<ModuleSound> ModuleSounds::read(const juce::String &name) const
	{
		const auto parameters = library.read(name);
		if (parameters == nullptr || !parameters->hasTagName(FILE_TAG))
			return std::nullopt;
		PresetState::upgrade(*parameters);
		auto sound = extract(SavedParameters(*parameters), 0);
		sound.name = PresetLibrary::legalName(name).toStdString();
		return sound;
	}
}
