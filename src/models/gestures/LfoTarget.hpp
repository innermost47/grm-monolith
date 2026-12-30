// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Destination of a module's LFO. Values are stored in sessions. Keep the two LFO-to-LFO
	// ranges intact, and append any new targets after them.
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
		LfoHarmonic,
		LfoMouth,
		LfoJaw,
		LfoTongue,
		LfoTongueHeight,
		LfoLips,
		LfoLarynx,
		LfoVelum,
		LfoShut,
		LfoRateBase,
		LfoDepthBase = LfoRateBase + LFOS_PER_MODULE,
		// Shared by the room, outside the per-voice knob lanes. Keep existing route numbers stable.
		LfoDistance = LfoDepthBase + LFOS_PER_MODULE,
		LFO_TARGET_COUNT
	};
}
