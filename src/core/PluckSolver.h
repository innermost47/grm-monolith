// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PluckPlan.hpp"
#include "models/SweepRates.hpp"

namespace instrument
{
	class PluckSolver
	{
	public:
		static SweepRates sweep(double fastSeconds, double slowSeconds);
		static PluckPlan solve(int tool, int span, int footprint);
	};
}
