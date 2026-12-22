// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "InstrumentBuilder.h"
#include "../models/ExciterType.hpp"
#include "../models/ModuleGeom.hpp"
#include "DrumConstants.hpp"
#include "FluteConstants.hpp"
#include "Flutes.h"
#include "JingleConstants.hpp"
#include "ShakeConstants.hpp"
#include "VocalConstants.hpp"

namespace instrument
{
	void InstrumentBuilder::choose(const KnobWriter &knobs, const std::string &suffix, int choice)
	{
		knobs.set(suffix, choice);
		if (suffix == vocal::SINGER_ID) // every singer has a tract, the first one too
			knobs.set("size", vocal::TRACT_LENGTHS[choice]);
		if (choice == 0) // the body as it is
			return;
		if (suffix == drums::PARAMETER)
			drum(knobs, choice);
		else if (suffix == jingles::PARAMETER)
			bells(knobs, choice);
		else if (suffix == flutes::PARAMETER)
			flute(knobs, choice);
	}

	void InstrumentBuilder::drum(const KnobWriter &knobs, int id)
	{
		knobs.set("keytrack", 0.0);
		knobs.set("exciter", ExciterStrike);
		knobs.set("pos", drums::NEUTRAL);
		knobs.set("hardness", drums::NEUTRAL);
		knobs.set("release", 0.0);
		if (id == DrumZones)
			return;
		const auto &head = drums::HEADS[id];
		knobs.set("material", head.material);
		knobs.set("size", head.diameter);
		knobs.set("thickness", head.thickness);
		knobs.set("tension", head.tension);
		knobs.set("loss", head.loss);
		knobs.set("tilt", head.tilt);
		knobs.set("force", head.force);
		knobs.set("pickup", drums::PICKUP);
		knobs.set("pitch", 0.0);
	}

	void InstrumentBuilder::bells(const KnobWriter &knobs, int id)
	{
		const auto &set = jingles::SETS[id];
		knobs.set("keytrack", 0.0);
		knobs.set("exciter", ExciterShake);
		knobs.set("material", set.material);
		knobs.set("size", set.diameter);
		knobs.set("thickness", set.thickness);
		knobs.set("loss", set.loss);
		knobs.set("tilt", 0.0);
		knobs.set("force", set.force);
		knobs.set("hardness", set.grains);
		knobs.set("release", 0.0);
		knobs.set(shaking::CADENCE_ID, set.struck ? shaking::ONCE : 0);
		knobs.set("pitch", 0.0);
	}

	void InstrumentBuilder::flute(const KnobWriter &knobs, int id)
	{
		const auto &spec = flutes::SPECS[id];
		knobs.set("geom", spec.geom);
		knobs.set("exciter", ExciterBlow);
		knobs.set("keytrack", 1.0);
		knobs.set("size", Flutes::length(spec));
		knobs.set("thickness", spec.bore);
		knobs.set("shape", flutes::NEUTRAL_BREATH);
		knobs.set("pos", 0.0);
		knobs.set("pickup", spec.geom == GEOM_CLOSED_TUBE ? 1.0 : 0.0);
		knobs.set("force", flutes::FORCE);
		knobs.set("hardness", 0.5);
		knobs.set("pitch", 0.0);
	}
}
