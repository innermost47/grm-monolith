// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument::power
{
	// The on/off switch of a module. Off, it keeps its body and its knobs, and sounds as a module without a body.
	constexpr const char *ID = "power";
	// The body a module takes when it is switched on without ever having had one.
	constexpr int FIRST_BODIES[NUM_MODULES] = {GEOM_STRING, GEOM_PLATE, GEOM_MEMBRANE, GEOM_OPEN_TUBE};

	inline int soundingBody(float power, int body) { return power >= 0.5f ? body : static_cast<int>(GEOM_OFF); }
}
