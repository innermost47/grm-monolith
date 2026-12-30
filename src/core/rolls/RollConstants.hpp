// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// Rolls: one gesture of the fingers that gives several strokes. Where they go is what tabla players do in slow accompaniment: at the end
// of a beat, the fastest before the first beat of the cycle, where the melody holds a note or rests (Goodway, "The Art of Tabla
// Accompaniment in Vilambit Ektal", Durham, 2020). The rest is choices, tuned by ear.
namespace instrument::roll
{
	constexpr double SHORT = 0.5;			   // quarters before the beat it falls on; a long one is twice that
	constexpr int CUTS[]{8, 4, 3, 2};		   // of that half
	constexpr double FASTEST = 0.054;		   // seconds: 18.4 strokes a second, the mean of tabla solos and two deviations over it (arXiv 2211.08790)
	constexpr double UNHURRIED = 0.085;		   // seconds: strokes twice as short as thirty-seconds only if they stay slower than that
	// Its rank by where it falls: the first beat of the loop, that of a bar, another beat; the long ones come later; chance moves them.
	constexpr double LOOP_END = 0.50, BAR_END = 0.64, BEAT_END = 0.82, LONGER = 0.13, SPREAD = 0.12;
	constexpr double BAR_CHANCE = 0.6, BEAT_CHANCE = 0.3; // that an idea has one there
	constexpr double SAME_PLACE = 0.1;		   // steps: closer than that, it is the same stroke
	constexpr double RINGING = 0.12;		   // later on a head that rings, for each second
	// It starts as a ghost and grows; the first of each four leans a little.
	constexpr double FROM = 0.24, TO = 0.72, GROWS = 1.4, LEANS = 1.12;
	// What it costs: a musician who plays all the time leaves no room, and a hand that has just done one waits.
	constexpr double CROWDED = 0.45, BUSY = 3.0; // strokes in the last beat that fill it
	constexpr double SPENT = 0.5, RESTS = 8.0;	 // quarters
}
