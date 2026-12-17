// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Destination of a module's LFO. Values are stored in sessions: append only, never reorder.
	enum LfoTarget
	{
		LfoNone = 0,
		LfoPitch,
		LfoTension,
		LfoSize,
		LfoThickness,
		LfoShape,
		LfoPosition,
		LfoPickup,
		LfoLoss,
		LfoTilt,
		LfoPan,
		LfoForce,
		LfoHardness,
		LfoVowel,
		LfoCall,
		LfoCallPitch,
		LfoToot,
		LfoNose,
		LfoVowelAmount,
		LfoRateBase,
		LfoDepthBase = LfoRateBase + LFOS_PER_MODULE,
		LFO_TARGET_COUNT = LfoDepthBase + LFOS_PER_MODULE
	};
}
