// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/IntensitySpan.hpp"
#include "models/RhythmRules.hpp"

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

	// What follows is a choice, not a measure. Three figures: calm, usual, at the most intense (IntensityLaw).
	// The stronger its place in the bar, the likelier a note, and the louder.
	constexpr int LEVELS = RhythmRules::LEVELS;
	constexpr RhythmRules NOTES{{{0.90, 0.95, 0.97}, {0.25, 0.65, 0.90}, {0.06, 0.40, 0.75}, {0.0, 0.15, 0.55}}, {0.10, 0.30, 0.65}, {0.15, 0.63, 0.90}, {0.85, 0.85, 0.85}, {1.0, 1.0, 1.0}};
	// A drum at its most intense hardly leaves a hole, whatever the others play.
	constexpr RhythmRules STROKES{{{0.95, 0.95, 1.0}, {0.35, 0.75, 1.0}, {0.12, 0.60, 0.96}, {0.02, 0.30, 0.85}}, {0.10, 0.30, 0.80}, {0.15, 0.63, 1.0}, {0.85, 0.85, 0.97}, {1.0, 1.0, 0.15}};
	constexpr double GROUNDED = 0.6; // from this intensity on, the first step of a drum is always struck, with its deepest stroke
	constexpr IntensitySpan LOUDNESS[LEVELS]{{0.55, 0.95, 1.0}, {0.50, 0.82, 0.92}, {0.46, 0.70, 0.76}, {0.42, 0.60, 0.62}}, LOUDNESS_SPREAD{0.03, 0.06, 0.08};
	// Among its strokes, from the deepest to the lightest. A calm hand stays with the deep ones.
	constexpr double STROKE_PLACE[LEVELS]{0.0, 0.35, 0.65, 0.85};
	constexpr IntensitySpan STROKE_REACH{0.5, 1.0, 1.2}, STROKE_SPREAD{0.20, 0.25, 0.40};
	// Past the usual intensity, a drummer goes more and more from one end of the head to the other: the centre, mostly on the strong
	// places, and the rim between them.
	constexpr IntensitySpan ENDS{0.0, 0.0, 0.75};
	constexpr double CENTRE_CHANCE[LEVELS]{0.9, 0.55, 0.45, 0.35}, END_WIDTH = 0.12; // of the way from the centre to the rim
	// What nobody expects from a drum, and still makes sense: an accent off the beat, mostly just before one, that comes back with the
	// groove; the beat it runs ahead of may stay empty. And over several bars, the last beat filled, from the rim to the centre.
	constexpr IntensitySpan SURPRISE{0.15, 0.45, 0.85}, ACCENT{0.70, 0.92, 1.0}, FILL{0.0, 0.15, 0.50};
	constexpr double AHEAD = 0.9, OFF_BEAT = 0.3, MISSING_BEAT = 0.5, DEEP_ACCENT = 0.5, FILL_FROM = 0.65; // the last one, of the accent
	// A rhythm is drawn place by place, or spread as evenly as it can be: a rule that gives the tresillo (3 notes over 8), the cinquillo
	// (5 over 8), the bossa nova (5 over 16) or the samba (7 over 16), each from any of its notes (Toussaint, "The Euclidean Algorithm
	// Generates Traditional Musical Rhythms", 2005).
	constexpr double EVEN_CHANCE = 0.5;
	// Beside another track. Along: on its strokes, seldom elsewhere. Answering: in its silences, seldom on its strokes.
	constexpr double ALONG = 0.85, ASIDE = 0.2, OVER = 0.1, IN_SILENCE = 1.5, LIKELIEST = 0.95;
	constexpr double DISSONANT_STRONG = 0.1, DISSONANT = 0.5; // a second, a seventh or a tritone against what it plays
	constexpr IntensitySpan ADDED{0.02, 0.10, 0.15}; // to the rhythm of the question, in its answer
	constexpr IntensitySpan MOST_REPEATS{1.0, 1.0, 2.0};					// of one note, in a row, by chance
	constexpr IntensitySpan WIDEST_LEAP{5.0, 12.0, 12.0}, LIFT{-4.0, 0.0, 4.0}; // semitones, the second moves the centre
	constexpr IntensitySpan RANGE_WIDTH{0.5, 1.0, 1.6}, PROXIMITY_WIDTH{0.6, 1.0, 2.0}; // of the two variances
	constexpr int SLIDE_REACH = 3; // semitones
	constexpr IntensitySpan SLIDE_CHANCE{0.20, 0.35, 0.40}, HOLD_CHANCE{0.85, 0.50, 0.15};
	// Beside all the others. Together they may play as much as one alone, and half as much again for each more; who comes last takes what
	// is left, seldom nothing. The strong places stay common, or no pulse is left.
	constexpr double EACH_MORE = 0.5, LEAST_ROOM = 0.35;
	constexpr double CROWDED = 0.7, CROWD_VARIANCE = 16.0; // how much a note is refused in the middle of what another plays; semitones squared
	// Going on from what is there. At most this share of its notes comes or goes at once; a note moves where it is; the force goes half of the way.
	constexpr double CHANGED = 0.35, EXCHANGED = 0.6, FORCE_WAY = 0.5;
	constexpr IntensitySpan RENOTED{0.08, 0.12, 0.20};
	// The octave of a track is that of its own notes: a melody that goes up with the intensity is still in it.
	constexpr double OTHER_OCTAVE = 9.0; // semitones
	constexpr int CENTRES[]{60, 67, 72, 55}; // of the four tracks, each in its register, where nothing is written yet
}
