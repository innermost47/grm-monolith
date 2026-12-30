// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/PlayerSounds.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/drums/DrumConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/modules/ParameterRegistry.h"
#include "core/modules/PlayerLinks.h"
#include "core/projects/PresetManager.h"
#include "core/scenes/SavedParameters.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_TAG = "PLAYER_SOUND";
		// Of each module, besides its instrument.
		constexpr const char *BESIDES[] = {"pan", "distance", feel::ON, feel::BLANK, feel::LEAST_ID, feel::MIDDLE_ID, feel::MOST_ID, timing::LOOSE_ID, mirror::ID, exchange::ID, feel::HEED_ID, feel::INFLUENCE_ID};

		std::string instrumentOf(const ModuleSound &sound)
		{
			return ModuleInstrument::name([&](const std::string &suffix)
			{
				const auto value = sound.values.find(suffix);
				return value != sound.values.end() ? value->second : 0.0f;
			});
		}
	}

	const std::vector<PlayerSound> &PlayerSounds::factory()
	{
		static const auto all = []
		{
			std::vector<PlayerSound> found;
			for (const auto &preset : PresetManager::shelves())
			{
				const auto saved = PresetManager::factorySound(preset.name);
				if (saved == nullptr)
					continue;
				const SavedParameters parameters(*saved);
				PlayerPairs::Parts parts{};
				const auto of = [&](int m, const char *suffix) { return parameters.value(juce::String(ParameterRegistry::modulePrefix(m)) + suffix, 0.0); };
				for (int m = 0; m < NUM_MODULES; ++m)
					parts[static_cast<std::size_t>(m)] = PlayerPairs::partOf(juce::roundToInt(of(m, "geom")), juce::roundToInt(of(m, "exciter")), juce::roundToInt(of(m, drums::PARAMETER)));
				const auto players = PlayerPairs::settled({}, {}, parts);
				for (int m = 0; m < NUM_MODULES; ++m)
				{
					const unsigned hands = players.handsOf(m);
					if (!players.shares(m) || (hands & ((1u << m) - 1u)) != 0)
						continue;
					PlayerSound sound;
					juce::StringArray names;
					for (int other = m; other < NUM_MODULES; ++other)
						if ((hands >> other & 1u) != 0)
						{
							auto one = ModuleSounds::ofParameters(parameters, other);
							for (const char *suffix : {"pan", "distance"})
								if (const auto *saidThere = parameters.find(juce::String(ParameterRegistry::modulePrefix(other)) + suffix))
									one.values[suffix] = static_cast<float>(saidThere->getDoubleAttribute(APVTS_PARAM_VALUE));
							names.add(instrumentOf(one));
							sound.modules.push_back(std::move(one));
						}
					sound.name = (PresetManager::titleOf(preset.name) + ": " + names.joinIntoString(" and ")).toStdString();
					found.push_back(std::move(sound));
				}
			}
			return found;
		}();
		return all;
	}

	PlayerSound PlayerSounds::capture(const State &state, unsigned modules)
	{
		PlayerSound sound;
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0)
			{
				auto one = ModuleSounds::capture(state, m);
				for (const char *suffix : BESIDES)
					one.values[suffix] = state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(m)) + suffix)->load();
				sound.modules.push_back(std::move(one));
			}
		return sound;
	}

	void PlayerSounds::apply(State &state, KnobRests &rests, const std::vector<int> &places, const PlayerSound &sound)
	{
		const PlayerLinks links(state);
		auto players = links.read();
		for (const int module : places)
			players.leave(module);
		for (std::size_t i = 0; i < places.size() && i < sound.modules.size(); ++i)
		{
			const auto &one = sound.modules[i];
			ModuleSounds::apply(state, rests, places[i], one);
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(places[i]), &rests);
			for (const char *suffix : BESIDES)
				if (const auto value = one.values.find(suffix); value != one.values.end())
					knobs.place(suffix, value->second);
		}
		const auto parts = links.parts();
		std::vector<int> hands; // the first two percussions
		std::copy_if(places.begin(), places.end(), std::back_inserter(hands), [&](int m) { return parts[static_cast<std::size_t>(m)].percussion; });
		if (hands.size() > 1)
			players.join(hands[0], hands[1]);
		links.write(players);
	}

	bool PlayerSounds::isOff(const State &state, int module)
	{
		const auto of = [&](const char *id) { return state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(module)) + id)->load(); };
		return power::soundingBody(of(power::ID), juce::roundToInt(of("geom"))) == GEOM_OFF;
	}

	std::vector<int> PlayerSounds::placesFor(State &state, int module, std::size_t count)
	{
		const auto players = PlayerLinks(state).read();
		std::vector<int> all;
		for (int m = 0; m < NUM_MODULES; ++m)
			all.push_back(m);
		const auto rank = [&](int m) { return m == module ? 0 : players.together(module, m) ? 1 : isOff(state, m) ? 2 : 3; };
		// Of two that are as good, the nearest that follows.
		const auto after = [module](int m) { return (m - module + NUM_MODULES) % NUM_MODULES; };
		std::stable_sort(all.begin(), all.end(), [&](int a, int b) { return rank(a) != rank(b) ? rank(a) < rank(b) : after(a) < after(b); });
		if (count > all.size())
			return {};
		all.resize(count);
		std::sort(all.begin(), all.end());
		return all;
	}

	bool PlayerSounds::save(const juce::String &name, const PlayerSound &sound, const juce::String &category) const
	{
		juce::XmlElement all(FILE_TAG);
		for (const auto &one : sound.modules)
			all.addChildElement(ModuleSounds::toXml(one).release());
		return library.write(name, all, category);
	}

	std::optional<PlayerSound> PlayerSounds::read(const juce::String &name) const
	{
		const auto all = library.read(name);
		if (all == nullptr || !all->hasTagName(FILE_TAG))
			return std::nullopt;
		PlayerSound sound;
		sound.name = PresetLibrary::legalName(name).toStdString();
		for (auto *child : all->getChildIterator())
		{
			auto one = ModuleSounds::fromXml(*child);
			if (!one)
				return std::nullopt;
			const SavedParameters parameters(*child);
			for (const char *suffix : BESIDES)
				if (const auto *said = parameters.find(juce::String(ParameterRegistry::modulePrefix(0)) + suffix))
					one->values[suffix] = static_cast<float>(said->getDoubleAttribute(APVTS_PARAM_VALUE));
			sound.modules.push_back(std::move(*one));
		}
		if (sound.modules.empty() || sound.modules.size() > static_cast<std::size_t>(NUM_MODULES))
			return std::nullopt;
		return sound;
	}
}
