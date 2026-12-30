// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/TopologyRegistry.h"
#include "core/bodies/topologies/BarTopology.h"
#include "core/bodies/topologies/BellTopology.h"
#include "core/bodies/topologies/ClosedTubeTopology.h"
#include "core/bodies/topologies/ConeTopology.h"
#include "core/bodies/topologies/MembraneTopology.h"
#include "core/bodies/topologies/OpenTubeTopology.h"
#include "core/bodies/topologies/PlateTopology.h"
#include "core/bodies/topologies/StringTopology.h"
#include "core/bodies/topologies/VocalTractTopology.h"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	const Topology *TopologyRegistry::forGeometry(int geom)
	{
		static const StringTopology stringTopology;
		static const BarTopology barTopology;
		static const MembraneTopology membraneTopology;
		static const BellTopology bellTopology;
		static const PlateTopology plateTopology;
		static const OpenTubeTopology openTubeTopology;
		static const ClosedTubeTopology closedTubeTopology;
		static const ConeTopology coneTopology;
		static const VocalTractTopology vocalTractTopology;

		switch (geom)
		{
		case GEOM_STRING:
			return &stringTopology;
		case GEOM_BAR:
			return &barTopology;
		case GEOM_MEMBRANE:
			return &membraneTopology;
		case GEOM_BELL:
			return &bellTopology;
		case GEOM_PLATE:
			return &plateTopology;
		case GEOM_OPEN_TUBE:
			return &openTubeTopology;
		case GEOM_CLOSED_TUBE:
			return &closedTubeTopology;
		case GEOM_CONE:
			return &coneTopology;
		case GEOM_VOCAL_TRACT:
			return &vocalTractTopology;
		default:
			return nullptr;
		}
	}
}
