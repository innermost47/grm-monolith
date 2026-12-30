// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "models/dice/Assembly.hpp"

namespace instrument
{
	// Throws the dice over the parts of an instrument: any strings on any body, whatever moves them.
	class AssemblyDraw
	{
	public:
		using Dice = std::mt19937;
		static Assembly draw(Dice &dice);
	};
}
