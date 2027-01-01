// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/midi/MappingTarget.hpp"

namespace instrument
{
	// A line of the table of what every control moves. `control`: as MidiLearnManager has it, for a button too.
	struct MappingLink
	{
		MappingTarget target;
		int control = -1;
		float low = 0.0f, high = 1.0f; // of a parameter
		bool reversed = false;

		bool operator==(const MappingLink &o) const { return target == o.target && control == o.control && low == o.low && high == o.high && reversed == o.reversed; }
	};
}
