// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The pitch of one singer around the written note: it slides to the note instead of jumping there, drifts, and
	// takes a vibrato once the note is settled. A perfectly steady pitch is what makes a synthetic voice sound so.
	class SungPitch
	{
	public:
		// `singer` sets this one apart from the rest of the section. `vibratoCents` 0 keeps the note straight.
		void start(int singer, double hz, double vibratoCents, double sampleRate);
		void aim(double hz);
		// Frequency of the coming sample, Hz.
		double next();

	private:
		void refresh();

		double target = 0.0;  // log2 Hz
		double current = 0.0; // log2 Hz, sliding to the target
		double slideKeep = 0.0;
		double seconds = 0.0; // since the note began
		double step = 0.0;	  // s between two refreshes
		double offset = 0.0;  // s, where this singer is in the drift
		double vibratoRate = 0.0;
		double vibratoCents = 0.0;
		double hertz = 0.0;
		int countdown = 0;
	};
}
