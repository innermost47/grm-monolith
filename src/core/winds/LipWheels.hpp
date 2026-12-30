// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::lipwheels
{
	// What each wheel of a keyboard moves on whoever blows with the lips.
	constexpr const char *WHEEL_ID = "lip_wheel", *PITCH_WHEEL_ID = "lip_bend";
	enum Wheel { Vibrato = 0, Tongue = 1, Breath = 2 };
	constexpr const char *WHEELS[] = {"Pitch vibrato", "Tongue", "Breath"}, *PITCH_WHEELS[] = {"Pitch", "Lip tension"};
	// Where the tongue ends, of its travel: near the hard palate, it opens the strong formant between 1 and 2 kHz that players sweep
	// (Tarnopolsky et al., Nature 436, 2005). The place itself is an estimate.
	constexpr double FRONT = 0.95, TOP = 0.9;
	// A tube holds the lips to its own note (measured on the didgeridoo). Tightened by half a semitone they raise it by a third of one,
	// and any further the drone dies. Slackened they drag it down, but only once they are far lower themselves.
	constexpr double TIGHT = 0.25, SLACK = 4.5;		 // of the interval the pitch wheel asks for
	constexpr double TIGHTEST = 0.5, SLACKEST = 9.0; // semitones
}
