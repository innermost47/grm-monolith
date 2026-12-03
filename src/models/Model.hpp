// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/CouplingMatrix.hpp"
#include "models/NoteMap.hpp"
#include "models/RoomConfig.hpp"

namespace instrument
{
	struct Model
	{
		BodyModuleParams modules[NUM_MODULES];
		NoteMap noteMaps[NUM_MODULES]; // the body each module plays on every note (keytracked modules only)
		CouplingMatrix coupling;
		RoomConfig room;
		double masterLevel = 0.0;
		double masterAutoGain = 1.0;
		double solvedSampleRate = 0.0;
	};
}
