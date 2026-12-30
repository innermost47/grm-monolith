// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// The hand of an accompanist: when each stroke lands, and how firm it is. Choices, tuned by ear, except where a source is given.
namespace instrument::timing
{
	constexpr const char *LOOSE_ID = "feel_loose"; // of each module: 0 the grid, 0.5 a natural hand, 1 twice as free
	constexpr float LOOSE = 0.5f;
	// A stroke is decided that long before its place, the furthest it can come early.
	constexpr double LEAD = 0.030, MOST_EARLY = 0.026; // seconds

	// What is listened to: beats back at half weight, and how many strokes make half of a certainty.
	constexpr double HABIT = 8.0, SPAN = 32.0, DOUBT = 3.0;
	// Round each place of the beat, in beats. The second half and the quarters may come late: a swing.
	constexpr double NEAR = 0.12, LATE_HALF = 0.22, LATE_QUARTER = 0.11;
	constexpr double SHUFFLE = 1.0 / 6.0, LEAST_SWING = 0.025, UNSTEADY = 0.07; // beats
	// A constant delay may be the hand, or the way of the sound through the machine: what is not known of it does not count. Under 10 to
	// 20 ms an ear does not tell a displaced stroke from a steady one (Proegler 1995, Benadon 2007, Butterfield 2007, in Polak, "Rhythmic
	// Feel as Meter", MTO 16.4, 2010).
	constexpr double KNOWN_DOUBT = 0.006, UNKNOWN_DOUBT = 0.018, MOST_LAG = 0.020; // seconds
	constexpr double USUAL_SPREAD = 0.014, TIGHTEST = 0.45, LOOSEST = 1.6;		   // seconds; shares

	// The hand. How long it remembers its last stroke, how late it is right after a firm one, how much a light stroke falls behind a firm
	// one, how far the skin is from one side to the other; and what a rested hand is early by, so that the whole stays on the beat.
	constexpr double RECOVERY = 0.18, HURRIED = 0.018, LIGHT = 0.009, REACH = 0.008, RESTED = 0.006; // seconds
	constexpr double ON_THE_BAR = 0.35; // of it, on the first beat: where everybody meets
	// The two hands of one stroke are never quite together. Double strokes of a jembe are heard as one from 15 to 50 ms (Polak, same paper):
	// this stays well under.
	constexpr double TWO_HANDS = 0.007;
	constexpr double PUSH = 0.008;	  // seconds, as the energy rises; the other way as it falls
	constexpr double SLOW = 4.0;	  // seconds: what it is rising from
	constexpr double APART = 0.012;	  // seconds: two strokes of one head never come closer, whatever moves them

	// How firm a stroke beside the base is, of those that are written: by the strength of its place, towards a deep one, right after one,
	// on the lighter spot.
	constexpr double GHOST[]{0.60, 0.52, 0.40, 0.28}, TOWARDS = 0.14, REBOUND = 0.08, OTHER = 0.05, FAINTEST = 0.16;
	constexpr double PASSING = 0.62; // a passing note of a melody
}
