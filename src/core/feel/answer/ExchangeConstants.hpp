// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// When an accompanist answers a phrase that stops dead, and what he makes of it. Choices, tuned by ear, except where a source is given.
namespace instrument::exchange
{
	constexpr const char *ID = "feel_answers"; // of each module: 0 never, 0.5 a natural musician, 1 each time that he can
	constexpr float SHARE = 0.5f;

	// What he weighs, in odds: above 0, he answers. The energy that the phrase left him, from the one that is worth no more than a silence; a
	// pulse to hold on to; a phrase that has landed on the first beat is over, one that hangs is a question.
	constexpr double WARM = 0.9, COOLEST = -0.6, WARMEST = 0.8, CLEAR = 0.4, FLOATING = 3.0, LANDED = -2.0, HANGS = 0.6;
	constexpr double ADRIFT = 0.6;							   // floating that much, there is no rhythm to take up
	// The exchange: he came back after the last answer, or nobody did; how much of it is left at the next stop. Each in his turn.
	constexpr double ACCEPTED = 0.8, IGNORED = -1.8, FORGETS = 0.4, HIS_TURN = 0.6;
	constexpr double EAGER = 3.0;							   // of the knob, from its middle to either end

	// The phrase: what he takes up. A silence that starts another one, in quarters; the fewest strokes; in bars, the shortest, and by that the
	// longest one: so much more than a whole one.
	constexpr double BREATH = 1.5, LEAST_BARS = 0.5;
	constexpr int LEAST = 3, SHORT = 4;						   // SHORT: strokes of a phrase inside an exchange (mirror::PHRASE)
	constexpr double READY = 0.15;							   // seconds: no hand is there sooner
	constexpr double SOFT = 0.55, FIRM = 0.40, FAINTEST = 0.35; // how hard he strikes after a soft phrase, how much more after a firm one; his lightest stroke, of it
	constexpr double RINGS = 1.0, APART = 0.02;				   // quarters: how long a stroke is held at most, how long before the next one it ends
}
