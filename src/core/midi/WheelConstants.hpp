// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::wheels
{
	// The pitch wheel bends the held notes of every module by up to this many semitones either way. A sitar and a
	// guzheng answer with their own hand instead (MeendSolver), and only upwards.
	constexpr const char *RANGE_ID = "bend_range";
	constexpr const char *RANGES[] = {"No bend", "Bend 1 st", "Bend 2 st", "Bend 3 st", "Bend 4 st", "Bend 5 st", "Bend 6 st",
									  "Bend 7 st", "Bend 8 st", "Bend 9 st", "Bend 10 st", "Bend 11 st", "Bend 12 st"};
	constexpr int DEFAULT_RANGE = 2; // the usual one of MIDI keyboards
	constexpr double SETTLED = 1e-4; // of the wheel's travel
	constexpr double SMOOTHING_SECONDS = 0.004; // over the steps of a coarse wheel

	// The modulation wheel adds a vibrato on the held notes, unless it has been learned by a knob.
	constexpr int MODULATION = 1; // MIDI controller
	constexpr int BREATH = 2;	  // MIDI controller: what is blown into it is the breath of a flute
	constexpr double VIBRATO_HZ = 5.5, VIBRATO_SEMITONES = 0.5; // the usual rate of a singer or a string player, at most a quarter tone each way
}
