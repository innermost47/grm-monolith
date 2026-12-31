// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/Inhalation.h"

namespace instrument
{
	class Lungs;

	// The air of one person, whatever notes they blow: it is the same from one note to the next, and under two at once.
	struct Chest
	{
		double volume = 0.0; // m^3
		int person = -1;	 // whose lungs they are; nobody has taken them yet
		Inhalation breath;			  // the one they take: begun as a note dies away, it goes on in the silence
		const Lungs *draws = nullptr; // the note in which they breathe in, for all the others
		bool aside = false;			  // through the nose, and the cheeks go on
		bool nosed = false;			  // through the nose at all
		bool blown = false, drawing = false; // since the last look
		unsigned notes = 0; // begun so far: each ends the breath that would have silenced it, in all the others too
		double sung = 1.0, before = 1.0; // s, since the last of them began, and what the one before it lasted
		double next = -1.0; // s, to the note they read ahead, negative when nothing is written
		bool holding = false, held = false; // a note that nobody has let go, since the last look and at that look
	};
}
