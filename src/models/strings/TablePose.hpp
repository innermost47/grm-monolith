// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyKind.hpp"
#include "models/strings/BridgeKind.hpp"
#include "models/strings/TableRelief.hpp"

namespace ui
{
	// The body under the bridge of a string as it is drawn: its knobs as shares of their travel (0 to 1), and how its table
	// moves now.
	struct TablePose
	{
		int kind = instrument::BodyNone, wood = 0;
		float width = 0.5f, thickness = 0.5f, arch = 0.5f, tension = 0.5f, depth = 0.5f, hole = 0.0f, seat = 0.5f, bridge = 0.3f;
		float listen = 1.0f;	// the share of the sound the body sends
		int carrier = instrument::BridgeAsBuilt;
		instrument::TableRelief relief; // the neck above
	};
}
