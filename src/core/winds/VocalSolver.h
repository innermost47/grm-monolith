// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/VocalPlan.hpp"

namespace instrument
{
	class VocalSolver
	{
	public:
		static VocalPlan solve(int style, int air, int throat = vocal::ClearThroat);
	};
}
