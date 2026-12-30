// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/HammerSpec.hpp"

namespace instrument
{
	class HammerSolver
	{
	public:
		static HammerSpec solve(int key, double length);
	};
}
