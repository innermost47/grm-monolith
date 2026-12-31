// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	class Lungs;

	// The air of one person, whatever notes they blow: it is the same from one note to the next, and under two at once.
	struct Chest
	{
		double volume = 0.0; // m^3
		int person = -1;	 // whose lungs they are; nobody has taken them yet
		const Lungs *draws = nullptr; // the note in which they breathe in, for all the others
		bool aside = false;			  // through the nose, and the cheeks go on
		bool blown = false, drawing = false; // since the last look
	};
}
