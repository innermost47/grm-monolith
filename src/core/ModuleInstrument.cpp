// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModuleInstrument.h"
#include "core/DrumConstants.hpp"
#include "core/FluteConstants.hpp"
#include "core/JingleConstants.hpp"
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
}
