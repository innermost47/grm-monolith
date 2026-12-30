// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyKind.hpp"
#include "models/strings/BridgeKind.hpp"

namespace instrument
{
	// The body of a string instrument as its maker sizes it (SI units). Its proportions belong to its kind (BodyShape).
	struct BodyDesign
	{
		int kind = BodyNone;
		int wood = 0;
		double width = 0.0;		// of the table, across the strings
		double thickness = 0.0; // of the table
		double arch = 0.0;		// how high the table rises over its rim
		double tension = 0.0;	// N/m, of a table made of skin
		double depth = 0.0;		// of the bowl
		double hole = 0.0;		// radius of the sound hole, 0 for a closed body
		double seat = 0.0;		// of the bridge: 0 as the instrument is built, -1 at the lower rim, 1 towards the neck
		double bridge = 0.0;	// thickness of the plate the strings stand on
		double listen = 1.0;	// from the string alone (0) to what the body sends into the air (1)
		int carrier = BridgeAsBuilt; // the bridge itself, BridgeKind

		// Whether both are the same piece of lutherie, wherever they are listened to.
		bool sameBody(const BodyDesign &o) const
		{
			return kind == o.kind && wood == o.wood && width == o.width && thickness == o.thickness && arch == o.arch &&
				   tension == o.tension && depth == o.depth && hole == o.hole && seat == o.seat && bridge == o.bridge && carrier == o.carrier;
		}
	};
}
