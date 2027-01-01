// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One control that moves one thing, and how far: from `low` to `high` of its travel, both from 0 to 1, or the other way round.
	struct MidiLink
	{
		int target = -1;  // a parameter or a button, by its rank
		int control = -1; // what is turned, struck or held: see whoever keeps it
		float low = 0.0f, high = 1.0f;
		bool reversed = false;

		float at(float turned) const { return low + (high - low) * (reversed ? 1.0f - turned : turned); }
		bool isWhole() const { return low == 0.0f && high == 1.0f && !reversed; }
		bool ties(const MidiLink &o) const { return target == o.target && control == o.control; } // the same two things, whatever its range
		bool operator==(const MidiLink &o) const { return ties(o) && low == o.low && high == o.high && reversed == o.reversed; }
		bool operator!=(const MidiLink &o) const { return !(*this == o); }
		bool isSet() const { return target >= 0 && control >= 0; }
	};
}
