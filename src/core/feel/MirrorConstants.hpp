// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// How an accompanist lets the rhythm of another musician into his own. Choices, tuned by ear, except where a source is given.
namespace instrument::mirror
{
	constexpr float SHOWN = 0.03f; // a force that differs by less is not worth a mark, nor keeping
	constexpr const char *ID = "feel_mirror"; // of each module: 0 its rhythm never moves, 0.5 a natural musician, 1 twice as open
	constexpr float SHARE = 0.5f;

	// The figure. Two strokes of one place are never as strong twice: this alike, two cycles are the same one, and this alike, a variation is
	// not worth a change.
	constexpr double SAME = 0.70, SETTLED = 0.90;
	constexpr double LONGER = 0.04;				// what a figure twice as long must explain better
	constexpr double DOUBT = 1.5, ENTER = 0.55; // strokes that came back which make half of a certainty; how sure before it is taken up
	constexpr int CYCLES = 2;					// that it is heard, at least; and for how many bars, the first one, then another one in its place
	constexpr double FIRST_BARS = 2.0, OTHER_BARS = 3.0;
	constexpr double ACCENT = 0.55;				// of the strongest: under it, a stroke fills between the accents. Evenly spread, these say nothing: that is the beat
	constexpr double THREES = 0.6;				// three for two is heard when it explains a beat that much better
	constexpr double LEARNING = 0.4, LEAVES = 0.4; // how fast one bar changes the trust in it; the trust under which it goes
	constexpr int STAYS = 4, FADES = 4;			// bars, once he has stopped: whole, then less and less
	constexpr double LETS_GO = 0.5;				// of it, each bar, once he plays something else
	constexpr double LOYAL = 0.1;				// how much surer another musician must be

	// What it does. On his accents and beside them, to the rank of an added stroke (GrooveStroke), and to the force of a written one, in odds.
	constexpr double ABSENT = -0.6;
	constexpr double SOONER = 0.40, LATER = 0.45, LEANS = 0.80, YIELDS = 0.55;
	constexpr double WITH_HIM = 0.80;			// how firm an added stroke becomes on his strongest accent
	constexpr double HOLDS = 0.10;				// in ranks: once he strikes an accent of the figure, how far his energy may sink before he leaves it. Whoever has taken a figure up keeps it
	constexpr double THREE_FOR_TWO = 0.30;		// the rank of his triplets, on his strongest accent

	// The pulse. Window in quarters; the shortest place of the grid that a hand can be judged against, in seconds; how far from its place in the
	// bar before a stroke is still the same one.
	constexpr double WINDOW = 8.0, FINEST = 0.11, AGAIN = 0.030;
	constexpr double SCATTERED = 0.35, GATHERED = 0.70; // the length of the mean of the strokes round their places: a floating hand, hardly more than chance; a clear one, 22 ms around the sixteenths at 90 BPM
	constexpr double RARELY = 0.40, ALWAYS = 0.80;		// the share of the strokes that come back in the next bar
	constexpr double KNOWN = 5.0;						// strokes that make half of a certainty
	constexpr double FAST = 9.0, FASTEST = 11.5;		// strokes a second. In long fast runs, a tabla keeps a firm pulse and does not follow (Goodway, 2020)
	constexpr double RUN = 1.0;							// seconds that it lasts, at least
	constexpr double FIRST_BEAT = 0.45, BEAT = 0.20;	// odds: how much firmer when it is clear, or when he runs
	constexpr double EMPTIES = 0.75, STEADIES = 0.35;	// how much later the added strokes come when he floats, and when he runs
	constexpr double NO_ROLL = 0.45;					// floating or running that much, no roll
	constexpr double FORGETS = 2.0;						// quarters after his last stroke

	// The gait: whether he plays twice as fast as the plain one, or half as fast. The plain one is the eighth, unless it lasts less or more than
	// that, in seconds. In doublings: to leave the plain gait, to come back to it, and what is too fast or too slow to be one. Bars of silence.
	constexpr double SHORTEST = 0.2, LONGEST = 0.55;
	constexpr double CHANGES = 0.7, RETURNS = 0.45, RUNS = 1.6, HARDLY = 2.3;
	constexpr int FEW = 3, GAIT_STAYS = 2;
	constexpr double RECEDES = 2.0;			   // odds: how light a written stroke becomes that half the speed leaves aside
	constexpr double TWICE = 0.85, HANDY = 0.09; // the force of a stroke that doubles another; seconds between two of them, at least

	// The dead stop. dB that a sound loses in that time when a hand mutes it; how long a key was held at the most; the energy that it comes from,
	// in odds; how long after the longest silence of his phrase it is no breath any more.
	constexpr double MUTED_DB = 18.0, MUTED_IN = 0.12, HELD = 0.6, ENERGY = 0.45, BREATH = 1.25, LEAST_SILENCE = 0.22, SURE = 0.06; // seconds
	constexpr int PHRASE = 6; // strokes, in the last seconds
	constexpr double PHRASE_SECONDS = 4.0, MOST_SILENCE = 1.2;
	constexpr double THREAD = 1.8, JOINS = 0.9; // odds: how soft it comes back, alone; and when he is there before
	constexpr double AFTER = 0.25; // quarters that an answer stays in sight after its last stroke
	constexpr double ALONE = 4.0, TOGETHER = 0.5; // seconds: how fast it finds its strength again

	// What the loudspeakers send back into a microphone. Seconds; the share of the strokes that must come back, with nearly the same delay.
	constexpr double ECHO = 0.12, STEADY = 0.007, MARGIN = 0.012, MOST = 0.75;
	constexpr int ECHOES = 8;
}
