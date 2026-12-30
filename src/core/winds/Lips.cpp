// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/Lips.h"
#include <algorithm>
#include <cmath>
#include "core/winds/BreathHand.h"
#include "core/winds/LipWheels.hpp"

namespace instrument
{
	void Lips::shape(BodyModuleParams &params, const HandControls &hand)
	{
		if (params.exciter != ExciterLips || params.lips.wheel != lipwheels::Tongue || hand.vibrato <= 0.0)
			return;
		params.mouth.tongue += (lipwheels::FRONT - params.mouth.tongue) * hand.vibrato;
		params.mouth.height += (lipwheels::TOP - params.mouth.height) * hand.vibrato;
	}

	double Lips::effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity)
	{
		HandControls blown = hand;
		if (params.lips.wheel != lipwheels::Breath)
			blown.vibrato = blown.swept = 0.0;
		return BreathHand::pushed(blown, struck * BreathHand::calmed(blown, velocity));
	}

	double Lips::tension(const BodyModuleParams &params, const HandControls &hand)
	{
		if (!params.lips.wheelTightens)
			return 1.0;
		const double asked = hand.wheel * params.bendRange;
		return std::exp2((asked > 0.0 ? std::min(lipwheels::TIGHT * asked, lipwheels::TIGHTEST) : std::max(lipwheels::SLACK * asked, -lipwheels::SLACKEST)) / SEMITONES_PER_OCTAVE);
	}
}
