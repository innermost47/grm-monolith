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

	// A column of air (its bore, not a solid, vibrates).
	constexpr bool isAirColumn(int geom)
	{
		return geom == GEOM_OPEN_TUBE || geom == GEOM_CLOSED_TUBE || geom == GEOM_CONE;
	}

	// A snare unit (snare-side head and wires) can be driven by a drum head.
	constexpr bool drivesSnareUnit(int geom)
	{
		return geom == GEOM_MEMBRANE;
	}
}
