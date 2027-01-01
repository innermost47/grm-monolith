// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One control that moves one thing.
	struct MidiLink
	{
		int target = -1;  // a parameter or a button, by its rank
		int control = -1; // what is turned, struck or held: see whoever keeps it

		bool operator==(const MidiLink &o) const { return target == o.target && control == o.control; }
		bool operator!=(const MidiLink &o) const { return !(*this == o); }
		bool isSet() const { return target >= 0 && control >= 0; }
	};
}
