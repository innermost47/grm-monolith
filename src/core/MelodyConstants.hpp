// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument::melody
{
	// Temperley's model of melody ("A Probabilistic Model of Melody Perception", ISMIR 2006): the chance of a note is the product of
	// three profiles, measured on over 6000 folk songs of the Essen collection. Range: a normal law round the centre of the melody.
	// Proximity: a normal law round the note before. Key: how often each degree is heard.
	// The two variances are the ones that give back his figure 2 (C major, centre 68, after a C4) within 5 % on every note.
	constexpr double RANGE_VARIANCE = 29.0, PROXIMITY_VARIANCE = 7.2; // semitones squared

	// His figure 1, summed over the two forms of each degree: 1, 2, 3, 4, 5, 6, 7. A scale that has a flat second or a sharp fourth
	// gives it the weight of its degree: that is what makes a mode heard.
	constexpr int DEGREES = 7;
	constexpr double MAJOR[DEGREES]{0.184, 0.156, 0.194, 0.114, 0.214, 0.079, 0.059};
	constexpr double MINOR[DEGREES]{0.192, 0.154, 0.181, 0.146, 0.201, 0.050, 0.075};
	constexpr int TRITONE = 6;

	// What follows is a choice, not a measure. The stronger its place in the bar, the likelier a note, and the louder.
	constexpr int LEVELS = 4; // the bar, a beat, half of it, the rest
	constexpr double NOTE_CHANCE[LEVELS]{0.95, 0.65, 0.40, 0.15}, STROKE_CHANCE[LEVELS]{0.95, 0.75, 0.60, 0.30};
	constexpr double LOUDNESS[LEVELS]{0.95, 0.82, 0.70, 0.60}, LOUDNESS_SPREAD = 0.06;
	constexpr double STROKE_PLACE[LEVELS]{0.0, 0.35, 0.65, 0.85}, STROKE_SPREAD = 0.25; // among its strokes, from the deepest to the lightest
	// A rhythm is drawn place by place, or spread as evenly as it can be: a rule that gives the tresillo (3 notes over 8), the cinquillo
	// (5 over 8), the bossa nova (5 over 16) or the samba (7 over 16), each from any of its notes (Toussaint, "The Euclidean Algorithm
	// Generates Traditional Musical Rhythms", 2005).
	constexpr double EVEN_CHANCE = 0.5, FEWEST = 0.3, MOST = 0.63; // of the steps
	// Beside another track. Along: on its strokes, seldom elsewhere. Answering: in its silences, seldom on its strokes.
	constexpr double ALONG = 0.85, ASIDE = 0.2, OVER = 0.1, IN_SILENCE = 1.5, LIKELIEST = 0.95;
	constexpr double DISSONANT_STRONG = 0.1, DISSONANT = 0.5; // a second, a seventh or a tritone against what it plays
	constexpr double KEPT = 0.85, ADDED = 0.10; // of the rhythm of the question, in its answer
	constexpr int MOST_REPEATS = 1;				// of one note, in a row, by chance
	constexpr int WIDEST_LEAP = OCTAVE_SEMITONES, SLIDE_REACH = 3; // semitones
	constexpr double SLIDE_CHANCE = 0.35, HOLD_CHANCE = 0.5;
	constexpr int CENTRES[]{60, 67, 72, 55}; // of the four tracks, each in its register, where nothing is written yet
}
