// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Voicing.hpp"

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
	};
}
