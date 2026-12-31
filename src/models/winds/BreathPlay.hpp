// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How a flute is blown while it sounds: what the lips do, what the wheels of a keyboard give to the breath, and its vibrato.
	struct BreathPlay
	{
		double lips = 0.5;			// 0 nearly shut, 1 wide open: how much air goes through, not how fast
		bool wheelBlows = true;		// the modulation wheel pushes the breath, instead of bending the note to and fro
		bool wheelOpens = false;	// the pitch wheel opens and shuts the lips, instead of bending the note
		double vibrato = 0.0;		// how far the pressure swings, over itself
		double vibratoRate = 5.0;	// Hz
		double vibratoDelay = 0.4;	// s, before it settles in a held note
		double leap = 0.0;			// how many of the strokes, the hardest first, aim straight at the next harmonic
		double slide = 0.01;		// s, for the fingers to go from one note to the next
		bool wheelFrees = false;	// the modulation wheel gives a reed more room between the lips
	};
}
