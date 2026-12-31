// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/midi/HandControls.hpp"

namespace instrument
{
	// The breath of a singer in the hand of the artist, as BreathHand gives it to whoever blows.
	class SungBreath
	{
	public:
		static bool is(int exciter, int style); // the drawn pulses of 0.6.0 have no lungs
		static bool is(const BodyModuleParams &params) { return is(params.exciter, params.vocal.style); }
		static bool speaks(const BodyModuleParams &params); // words, and not vowels alone
		// How hard the singer pushes: that effort, 0 to 1, as the hand leaves it.
		static double effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity);
	};
}
