// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModuleInstrument.h"
#include "core/DrumConstants.hpp"
#include "core/FluteConstants.hpp"
#include "core/JingleConstants.hpp"
#include "core/ParameterRegistry.h"
#include "core/VocalConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		// The parameter that names it, and its choice.
		std::pair<std::string, int> chosen(const ModuleInstrument::Reader &value)
		{
			const auto choice = [&value](const std::string &id) { return static_cast<int>(value(id) + 0.5f); };
			const auto menu = ModuleInstrument::suffix(choice("geom"), choice("exciter"), choice("keytrack") != 0);
			// The first choice of a menu is a body left as it is; a voice always has a style.
			const std::string named = !menu.empty() && (choice(menu) > 0 || menu == vocal::STYLE_ID) ? menu : "geom";
			return {named, choice(named)};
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
		return {};
	}

	std::string ModuleInstrument::name(const Reader &value)
	{
		const auto [suffix, choice] = chosen(value);
		const auto id = ParameterRegistry::modulePrefix(0) + suffix;
		for (const auto &def : ParameterRegistry::definitions())
			if (def.id == id)
				return def.choices.at(static_cast<std::size_t>(choice));
		return {};
	}

	std::string ModuleInstrument::id(const Reader &value)
	{
		const auto [suffix, choice] = chosen(value);
		return suffix + ":" + std::to_string(choice);
	}
}
