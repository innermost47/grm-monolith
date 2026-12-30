// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/topologies/Topology.h"

namespace instrument
{
	// Maps a ModuleGeom value to its shared, stateless topology instance.
	class TopologyRegistry
	{
	public:
		// Returns nullptr for GEOM_OFF.
		static const Topology *forGeometry(int geom);
	};
}
