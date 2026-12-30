// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// The strokes that Feel adds, and how it comes in. Choices, tuned by ear.
namespace instrument::live
{
	constexpr double REACH_FROM = 0.30, REACH_SPAN = 0.66; // the last rank that is played (GrooveStroke), from as written to fullest
	constexpr double EARLY = 1.0;						   // under 1, the first ones come sooner than the last
	constexpr double STILL = 0.04;						   // of the way there: under it, the score alone
	constexpr double RISEN = 0.35, RESTED = 0.05;		   // of the way: once it has gone up and come back, the next idea is another one
	constexpr int VARY_EVERY = 4;						   // turns of the loop: in the last of them, one or two strokes come or go
	constexpr double VARY = 0.12;						   // by how much their ranks move
	constexpr double PASSING = 0.10;					   // a passing note comes later than a stroke would
	constexpr double SHARE = 0.9, APART = 0.1, LEAST = 0.2; // steps: how long one lasts, how long before the next it ends, the shortest
	// The entry: what makes a stroke an accent, against the loudest; how much later the softest strokes of the figure come; under so many
	// strokes in a bar, it is no figure.
	constexpr double ACCENT = 0.75, FIGURE = 0.45;
	constexpr int LEAST_FIGURE = 3;
	constexpr double ENTRY_FROM = 0.25, ENTRY_SPAN = 0.65;		// the last rank that is played, from a calm introduction to the fullest
	constexpr double ENTRY_LEVEL = 0.8, ENTRY_SOFT = 0.55;		// of its last stroke; of it, where it starts from: it grows towards the first beat
	constexpr float FAINTEST = 0.22f;							// of the strokes of a figure, against the loudest
}
