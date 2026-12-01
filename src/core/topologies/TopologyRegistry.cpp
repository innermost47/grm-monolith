// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/TopologyRegistry.h"
#include "core/topologies/BarTopology.h"
#include "core/topologies/DiscTopology.h"
#include "core/topologies/MembraneTopology.h"
#include "core/topologies/StringTopology.h"
#include "core/topologies/TubeTopology.h"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	const Topology *TopologyRegistry::forGeometry(int geom)
	{
		static const StringTopology stringTopology;
		static const BarTopology barTopology;
		static const MembraneTopology membraneTopology;
		static const DiscTopology discTopology;
		static const TubeTopology tubeTopology;

		switch (geom)
		{
		case GEOM_OFF:
			return nullptr;
		case GEOM_STRING:
			return &stringTopology;
		case GEOM_BAR:
			return &barTopology;
		case GEOM_MEMBRANE:
			return &membraneTopology;
		case GEOM_DISC:
			return &discTopology;
		default:
			// GEOM_PLATE has no dedicated model yet and resolves to the tube (audit finding, fixed in CORE-3).
			return &tubeTopology;
		}
	}
}
