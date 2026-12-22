// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/VocalPlan.hpp"

namespace instrument
{
	class VocalSolver
	{
	public:
		static VocalPlan solve(int style, int air, int throat = vocal::ClearThroat);
		// Moving a velocity or LFO changes the closing duration. Evaluate
		// only the remaining pulse-shape term on the audio thread.
		static double aspiration(const VocalPlan &plan, double closing);
	};
}
