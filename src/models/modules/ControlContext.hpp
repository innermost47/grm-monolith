// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/BodyKind.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	// What decides the meaning of a module's knobs (ModuleControls).
	struct ControlContext
	{
		int geom = GEOM_OFF;
		int exciter = ExciterStrike;
		bool keytrack = true;
		int voiceStyle = vocal::Choir;
		int stringSet = 0, stringBridge = 0;
		bool piano = false;
		int drum = 0, jingles = 0, flute = 0;
		int body = BodyNone;	// under the bridge of a string
		bool pickup = true;		// the string itself is heard, not only that body
		bool snares = true;		// they touch the head
		int table = 0, carrier = 0; // of that body: TableWoods, BridgeKind
		bool vibrato = true;	// the breath of a flute has one
		int reed = 0;			// of the list of reed instruments
		bool natural = false;	// a flute without holes
	};
}
