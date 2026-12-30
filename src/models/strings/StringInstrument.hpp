// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/Neck.hpp"
#include "models/midi/Voicing.hpp"

namespace instrument
{
	// What comes with a set of strings when it is picked in a menu: what they stand on, what they are drawn from, what moves
	// them, where, and how many notes at once.
	struct StringInstrument
	{
		int body;	  // BodyKind
		int material; // MaterialId of the equivalent cylinder
		int exciter;  // ExciterType
		int tool;	  // pluck::Tool
		double place; // along the open string, from its bridge
		Voicing voicing;
		Neck neck;
		int sa;		   // MIDI key its open strings of rhythm and of sympathy are tuned from, 0 for an instrument without them
		int melody[2]; // the string whose keys, and those above, stay to the melody once the low ones pluck its open strings: those
					   // of the rhythm, then those of sympathy too
	};
}
