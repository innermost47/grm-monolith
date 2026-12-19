// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PluckPlan.hpp"

namespace instrument
{
	class PluckSolver
	{
	public:
		static PluckPlan solve(int tool, int span, int footprint);
	};
}
