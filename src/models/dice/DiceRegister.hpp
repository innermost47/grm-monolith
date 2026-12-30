// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/PatternId.hpp"

namespace instrument
{
	// Where the dice last drew a melody: its register, whatever its notes make of it, as long as nobody has moved them.
	struct DiceRegister
	{
		PatternId pattern;
		int centre = 0;
		double middle = 0.0; // of its notes
	};
}
