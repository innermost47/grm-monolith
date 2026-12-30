// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// How a drummer builds a rhythm: a base that comes back, and what goes round it. Choices, except where a source is given.
namespace instrument::groove
{
	// Where a stroke lands decides what it says: the deepest carries, one halfway answers, the lightest fill. Of the way from the deepest
	// spot of the drum to its lightest.
	constexpr double DEEP_TO = 0.2, OPEN_AT = 0.5, OPEN_WIDTH = 0.15, SECOND_FROM = 0.42, SECOND_SPAN = 0.40, OTHER_DEEP = 0.25, OPEN_RINGS = 0.4;
	// The other hand fills with a stroke that does not ring, far from the light one: the "ke" that answers "te".
	constexpr double DRY = 0.2, ACROSS = 0.5, OTHER_HAND = 0.6; // of the longest ring; of the way; how often it does
	// The base: the deep strokes on every other beat, answered on the beats between; or spread as evenly as they can be over the pulses
	// (MelodyDraw::spread), answered in the middle of each hole.
	constexpr double ON_BEATS = 0.35, FEWEST_DEEP = 0.25, MOST_DEEP = 0.45, BREATH = 0.3; // of the pulses; the chance that a long loop drops its deep strokes for a while
	// One to three strokes more make it this rhythm and no other. Half of them pull on a beat from just before: a rhythm that is a little
	// off its beats makes one move the most, neither a square one nor a scattered one (Witek and others, "Syncopation, body-movement and
	// pleasure in groove music", PLoS ONE 9, 2014).
	constexpr double MOST_ANSWERS = 3.0, PULLING = 0.5;
	// The order in which they come (GrooveStroke::rank).
	constexpr double DEEP_FROM = 0.06, DEEP_SPAN = 0.16, OPEN_FROM = 0.14, OPEN_SPAN = 0.22, ANSWER_FROM = 0.30, ANSWER_SPAN = 0.16;
	constexpr double ORNAMENT[]{0.35, 0.46, 0.55, 0.84}, ORNAMENT_SPREAD = 0.36, PICKUP = 0.14; // by the strength of its place; sooner just before a deep stroke
	constexpr double TERNARY_CHANCE = 0.20, TERNARY_CLOSING = 0.50, TERNARY_SHORT = 0.35, TERNARY_FROM = 0.28, TERNARY_SPAN = 0.45; // three for two: anywhere, on the last beat; on half a beat
	constexpr double LIGHTEST = 0.6;	  // of the ornaments, on the lightest spot
	constexpr double QUIETER = 0.82;	  // an ornament beside a stroke of the base
	constexpr double RINGING = 0.30;	  // how much later a stroke comes that would cover what still rings
	constexpr double COVERED = 0.3;		  // of it, for three for two: they are one gesture, that is meant to be heard over the rest
	constexpr double REACH_FROM = 0.10, REACH_SPAN = 0.86; // the last rank that is played, from calm to full
	// Beside others: on their strokes, in their silences, and with less room.
	constexpr double WITH = 0.4, WITHOUT = 0.35, OVER = 0.55, BETWEEN = 0.85, CROWDED = 0.5, MET = 0.25;
	// One hand comes back to the head in 150 to 200 ms, 5 to 7 strokes a second (Fujii, Kudo, Ohtsuki and Oda, "Tapping performance and
	// underlying wrist muscle activity of non-drummers, drummers, and the world's fastest drummer", Neuroscience Letters 459, 2009); two
	// hands take turns.
	constexpr double HAND_SECONDS = 0.15;
	constexpr double SAME_PLACE = 0.3; // steps: two strokes closer than that are one
}
