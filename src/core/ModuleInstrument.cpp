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

	std::string ModuleInstrument::name(const std::function<float(const std::string &)> &value)
	{
		const auto choice = [&value](const std::string &id) { return static_cast<int>(value(id) + 0.5f); };
		const auto text = [&choice](const std::string &id)
		{
			for (const auto &def : ParameterRegistry::definitions())
				if (def.id == ParameterRegistry::modulePrefix(0) + id)
					return def.choices.at(static_cast<std::size_t>(choice(id)));
			return std::string();
		};
		const auto menu = suffix(choice("geom"), choice("exciter"), choice("keytrack") != 0);
		// The first choice of a menu is a body left as it is; a voice always has a style.
		return text(!menu.empty() && (choice(menu) > 0 || menu == vocal::STYLE_ID) ? menu : "geom");
	}
}
