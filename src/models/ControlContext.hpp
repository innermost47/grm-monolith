// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/VocalConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"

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
	};
}
