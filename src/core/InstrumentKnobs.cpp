// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/InstrumentKnobs.h"
#include "models/SceneSound.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include "core/BodyConstants.hpp"
#include "core/CoreConstants.hpp"
#include "core/DrumConstants.hpp"
#include "core/FluteConstants.hpp"
#include "core/JingleConstants.hpp"
#include "core/KeyRangeConstants.hpp"
#include "core/MixerConstants.hpp"
#include "core/ModulePower.hpp"
#include "core/ParameterRegistry.h"
#include "core/PlayerConstants.hpp"
#include "core/RoomKeyConstants.hpp"
#include "core/StringSetConstants.hpp"
#include "core/TemperamentConstants.hpp"
#include "core/VocalConstants.hpp"

namespace instrument
{
	namespace
	{
		template <class List>
		bool holds(const List &list, const std::string &one) { return std::find(std::begin(list), std::end(list), one) != std::end(list); }

		using ByModule = std::array<InstrumentKnobs::Places, NUM_MODULES>;

		// Of every module, the knobs whose suffix is among these.
		template <class List>
		ByModule placesOf(const List &suffixes)
		{
			ByModule found;
			const auto &defs = ParameterRegistry::definitions();
			for (std::size_t i = 0; i < defs.size(); ++i)
				for (int m = 0; m < NUM_MODULES; ++m)
					if (const auto prefix = ParameterRegistry::modulePrefix(m); defs[i].id.rfind(prefix, 0) == 0 && holds(suffixes, defs[i].id.substr(prefix.size())))
						found[static_cast<std::size_t>(m)].push_back(i);
			return found;
		}
	}

	bool InstrumentKnobs::carries(const std::string &suffix)
	{
		static const std::string stays[] = {"pan", "distance", "out_mix", STEM_ROOM_ID, "keyboard", SEQ_ROUTE_ID, power::ID, mixer::MUTE_ID, mixer::SOLO_ID,
											keyrange::LOW_ID, keyrange::HIGH_ID, keyrange::OCTAVE_ID, player::ID};
		return !temperament::isScale(suffix) && !roomkeys::isCurve(suffix) && !holds(stays, suffix);
	}

	const std::vector<std::string> &InstrumentKnobs::suffixes()
	{
		static const auto all = []
		{
			std::vector<std::string> found;
			const auto prefix = ParameterRegistry::modulePrefix(0);
			for (const auto &def : ParameterRegistry::definitions())
				if (def.id.rfind(prefix, 0) == 0)
					found.push_back(def.id.substr(prefix.size()));
			return found;
		}();
		return all;
	}

	const std::vector<std::string> &InstrumentKnobs::library()
	{
		static const auto transferable = []
		{
			std::vector<std::string> found;
			for (const auto &suffix : suffixes())
				if (carries(suffix) && !ParameterRegistry::isSession(ParameterRegistry::modulePrefix(0) + suffix))
					found.push_back(suffix);
			return found;
		}();
		return transferable;
	}

	unsigned InstrumentKnobs::changed(const SceneSound &before, const SceneSound &after)
	{
		// Moving between the host's normalised value and the knob may round by a few millionths.
		const auto &defs = ParameterRegistry::definitions();
		unsigned mask = 0;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto i = static_cast<std::size_t>(m);
			if (!(before.names[i] == after.names[i]))
				mask |= 1u << m;
			for (auto index : of(m))
				if ((before.values[index] != after.values[index] && std::abs(defs[index].travelOf(before.values[index]) - defs[index].travelOf(after.values[index])) > 5e-6f) ||
					(index < before.rests.size() && index < after.rests.size() && before.rests[index] != after.rests[index]))
				{
					mask |= 1u << m;
					break;
				}
		}
		return mask;
	}

	const InstrumentKnobs::Places &InstrumentKnobs::of(int module)
	{
		static const auto all = placesOf(suffixes());
		return all[static_cast<std::size_t>(module)];
	}

	int InstrumentKnobs::moduleOf(std::size_t place)
	{
		static const auto all = []
		{
			std::vector<int> owners(ParameterRegistry::definitions().size(), -1);
			for (int m = 0; m < NUM_MODULES; ++m)
				for (const auto one : of(m))
					owners[one] = m;
			return owners;
		}();
		return place < all.size() ? all[place] : -1;
	}

	unsigned InstrumentKnobs::picked(const std::vector<float> &before, const std::vector<float> &after)
	{
		static const std::string lists[] = {"geom", "material", "exciter", "string_set", "string_bridge", body::KIND_ID, body::WOOD_ID, body::CARRIER_ID, courses::MATTER_ID,
											drums::PARAMETER, jingles::PARAMETER, flutes::PARAMETER, vocal::STYLE_ID, vocal::SINGER_ID};
		static const auto all = placesOf(lists);
		unsigned found = 0;
		if (before.size() == after.size())
			for (int m = 0; m < NUM_MODULES; ++m)
				for (const auto place : all[static_cast<std::size_t>(m)])
					if (place < before.size() && before[place] != after[place])
						found |= 1u << m;
		return found;
	}
}
