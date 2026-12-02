// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Vibrating body of a module. Values are stored in sessions: append only, never reorder.
	enum ModuleGeom
	{
		GEOM_OFF = 0,
		GEOM_STRING,
		GEOM_BAR,
		GEOM_MEMBRANE,
		GEOM_BELL,
		GEOM_PLATE,
		GEOM_OPEN_TUBE,
		GEOM_CLOSED_TUBE,
		GEOM_CONE,
		GEOM_VOCAL_TRACT,
		GEOM_COUNT
	};

	// Snare wires can lie under a head, a plate or a disc.
	constexpr bool holdsSnareWires(int geom)
	{
		return geom == GEOM_MEMBRANE || geom == GEOM_PLATE || geom == GEOM_BELL;
	}
}
