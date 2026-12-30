// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The open end of a tube, heard a metre away: a small source whose pressure follows the acceleration of the air it moves,
	// twice as strong in front once the bell is wider than the sound (ka > 1), where it no longer goes around it.
	class Bell
	{
	public:
		void reset() { gain = wide = last = shadow = 0.0; } // no bell
		bool open() const { return wide > 0.0; }
		void tune(double radius, double sampleRate); // m
		double radiated(double velocity); // Pa, for m/s at the opening

	private:
		double gain = 0.0, wide = 0.0, turn = 0.0; // the gain slides to that of the width
		double last = 0.0, shadow = 0.0;
	};
}
