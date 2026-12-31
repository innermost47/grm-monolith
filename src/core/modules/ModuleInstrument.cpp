// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ModuleInstrument.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "core/drums/JingleConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		int choiceOf(const ModuleInstrument::Reader &value, const std::string &id) { return static_cast<int>(value(id) + 0.5f); }

		// A piano whose strings do not say so: the only one there was, on its own table and as it was built.
		bool unnamedPiano(const ModuleInstrument::Reader &value)
		{
			const int set = choiceOf(value, "string_set");
			return choiceOf(value, "geom") == GEOM_STRING && choiceOf(value, "keytrack") != 0 && set != PianoStrings
				   && courses::isPiano(set, choiceOf(value, "exciter"), value("shape"));
		}

		// The parameter that names it, and its choice.
		std::pair<std::string, int> chosen(const ModuleInstrument::Reader &value)
		{
			const auto choice = [&value](const std::string &id) { return choiceOf(value, id); };
			const auto menu = ModuleInstrument::suffix(choice("geom"), choice("exciter"), choice("keytrack") != 0);
			// The first choice of a menu is a body left as it is; a voice always has a style.
			const std::string named = !menu.empty() && (choice(menu) > 0 || menu == vocal::STYLE_ID) ? menu : "geom";
			return {named, choice(named)};
		}

		// Strings on another body than theirs: both are named.
		std::string elsewhere(const ModuleInstrument::Reader &value, const std::string &suffix, int choice)
		{
			const int kind = ModuleInstrument::line(value, body::KIND_ID, choiceOf(value, body::KIND_ID));
			if (suffix != "string_set" || choice == GenericStrings || !body::known(kind) || kind == courses::INSTRUMENTS[choice].body)
				return {};
			const std::string name = body::SHAPES[kind].name;
			return " / " + name.substr(0, name.find(' '));
		}
	}

	std::string ModuleInstrument::suffix(int geom, int exciter, bool keytrack)
	{
		if (geom == GEOM_OFF)
			return {};
		if (geom == GEOM_STRING)
			return keytrack ? "string_set" : "";
		if (geom == GEOM_MEMBRANE)
			return drums::PARAMETER;
		if (geom == GEOM_BELL)
			return jingles::PARAMETER;
		if (exciter == ExciterVoice)
			return vocal::STYLE_ID;
		if ((geom == GEOM_OPEN_TUBE || geom == GEOM_CLOSED_TUBE) && exciter == ExciterBlow)
			return flutes::PARAMETER;
		if ((geom == GEOM_CLOSED_TUBE || geom == GEOM_CONE) && exciter == ExciterReed)
			return reeds::PARAMETER;
		return {};
	}

	std::string ModuleInstrument::name(const Reader &value)
	{
		const auto [suffix, choice] = unnamedPiano(value) ? std::pair<std::string, int>{"string_set", PianoStrings} : chosen(value);
		const auto id = ParameterRegistry::modulePrefix(0) + suffix;
		for (const auto &def : ParameterRegistry::definitions())
			if (def.id == id)
				return def.choices.at(static_cast<std::size_t>(choice)) + elsewhere(value, suffix, choice);
		return {};
	}

	std::string ModuleInstrument::id(const Reader &value)
	{
		const auto [suffix, choice] = chosen(value);
		return suffix + ":" + std::to_string(choice);
	}

	int ModuleInstrument::line(const Reader &value, const std::string &suffix, int choice)
	{
		const bool strings = suffix == "string_set", matter = suffix == courses::MATTER_ID;
		if (!strings && !matter && suffix != body::KIND_ID)
			return choice;
		if (unnamedPiano(value))
			return strings ? static_cast<int>(PianoStrings) : 0;
		return matter ? courses::matterOf(static_cast<StringSet>(choiceOf(value, "string_set")), choice, choiceOf(value, "material")) + 1 : choice;
	}
}
