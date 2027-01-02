// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/PitchLine.hpp"

namespace instrument
{
	// The pitch of one singer around the written note: it slides to the note instead of jumping there, drifts, and
	// takes a vibrato once the note is settled. A perfectly steady pitch is what makes a synthetic voice sound so.
	class SungPitch
	{
	public:
		// `singer` sets this one apart from the rest of the section. `vibratoCents` 0 keeps the note straight.
		void start(int singer, double hz, double vibratoCents, double sampleRate, double drifts = 1.0); // `drifts` 0: the nerves of that person already waver
		// Another note on the same breath: the pitch slides there from where it is, and words keep their vibrato across the slide.
		void join(double hz, double vibratoCents);
		void aim(double hz);
		void draw(const PitchLine &wanted) { line = wanted; }
		double held() const { return seconds - began; } // s, since the note began
		double sung() const { return seconds - breath; } // s, across all notes on this breath
		void inhale() { breath = seconds; }
		void swing(double cents) { vibratoCents = cents; } // as wide as that from now on
		// Frequency of the coming sample, Hz.
		double next();
		double muscles() const; // Hz, what the folds are stretched for now: the slide, without the vibrato around it

	private:
		void refresh();
		void turnTo(double wanted); // another note, log2 Hz: how slowly the muscles go there

		double target = 0.0;  // log2 Hz
		double current = 0.0; // log2 Hz, sliding to the target
		double slideKeep = 0.0;
		PitchLine line;
		double speed = 0.0;	  // octaves a second, of a drawn line
		double slowness = 0.02; // s, its time constant
		double seconds = 0.0; // since the singer began
		double breath = 0.0;  // s, when this breath began
		double began = 0.0;	  // s, when the note did
		double swung = 0.0;	  // cents, of the vibrato now
		double step = 0.0;	  // s between two refreshes
		double offset = 0.0;  // s, where this singer is in the drift
		double vibratoRate = 0.0;
		double vibratoCents = 0.0;
		double drifting = 1.0;
		double hertz = 0.0;
		int countdown = 0;
	};
}
