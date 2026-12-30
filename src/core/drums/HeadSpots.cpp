// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/HeadSpots.h"
#include "core/engine/CoreConstants.hpp"
#include "core/drums/Drums.h"
#include "core/bodies/topologies/TopologyRegistry.h"

namespace instrument
{
	int HeadSpots::of(const BodyModuleParams &body, StrokeSpot *found)
	{
		int count = 0;
		for (int pad = 0; pad < DRUM_PADS; ++pad)
			if (const auto stroke = Drums::padStroke(body.drum, body.pads, pad); stroke.plays())
				found[count++] = {FIRST_PAD_KEY + pad, Drums::landing(stroke, body.pos), ring(body, stroke.palm)};
		return count;
	}

	double HeadSpots::ring(const BodyModuleParams &body, double palm)
	{
		const auto *topology = TopologyRegistry::forGeometry(body.geom);
		return topology == nullptr ? 0.0 : 1.0 / (PI * topology->fundamental(body) * body.loss + MODE_BASE_DAMPING + palm); // of its lowest mode (ResonatorBank::setup)
	}
}
