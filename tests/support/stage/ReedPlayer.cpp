// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/ReedPlayer.h"
#include "core/bodies/topologies/ConeTopology.h"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "core/winds/Reeds.h"

namespace grmtest
{
	using namespace instrument;

	ReedPlayer::ReedPlayer(int made)
	{
		const auto &spec = reeds::SPECS[made];
		set("geom", spec.geom);
		set("exciter", ExciterReed);
		set(reeds::PARAMETER, made);
		set("size", Reeds::length(spec));
		set("thickness", spec.bore);
		set("shape", spec.geom == GEOM_CONE ? ConeTopology::shapeOf(Reeds::taper(spec)) : 0.0);
		set("pos", PARAM_POSITION_MIN);
		set("pickup", PARAM_POSITION_MAX);
		set("force", reeds::FORCE);
		set("breathing", EndlessBreath);
		for (const auto &knob : reeds::REED)
			set(knob.id, spec.reed.*knob.value * knob.shown);
	}
}
