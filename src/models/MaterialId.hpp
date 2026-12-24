// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Material of a module's body. Values are stored in sessions: append only, never reorder.
	enum MaterialId
	{
		MATERIAL_STEEL = 0,
		MATERIAL_BRASS,
		MATERIAL_BELL_BRONZE,
		MATERIAL_ALUMINIUM,
		MATERIAL_GLASS,
		MATERIAL_ROSEWOOD,
		MATERIAL_SPRUCE,
		MATERIAL_NYLON,
		MATERIAL_MYLAR,
		MATERIAL_GOATSKIN,
		MATERIAL_COCONUT,
		MATERIAL_GUT,
		MATERIAL_SILK,
		MATERIAL_SNAKESKIN,
		MATERIAL_COUNT
	};
}
