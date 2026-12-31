// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/SungBreath.h"
#include "core/winds/BreathHand.h"
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/ExciterType.hpp"

namespace instrument
{
	bool SungBreath::is(int exciter, int style) { return exciter == ExciterVoice && style != vocal::Legacy; }

	bool SungBreath::speaks(const BodyModuleParams &p) { return p.geom != GEOM_OFF && p.exciter == ExciterVoice && p.vocal.style == vocal::Words; }

	double SungBreath::effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity)
	{
		HandControls blown = hand;
		if (!params.vocal.wheelBlows)
			blown.vibrato = blown.swept = 0.0;
		return BreathHand::pushed(blown, struck * BreathHand::calmed(blown, velocity));
	}
}
