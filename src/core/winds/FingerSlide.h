// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The fingers of a player who goes from one note to the next along the holes of one pipe, in the same breath. A hole shortens the pipe
	// as soon as it starts to open, and little more once it is half open: the pitch goes that way, hole after hole.
	class FingerSlide
	{
	public:
		// From one note (Hz, and how hard it was played) to the next, in that many seconds.
		void start(double from, double to, double struck, double next, double seconds);
		void stop() { moving = false; }
		void retune(double ratio); // the tuning changes on the way
		bool isMoving() const { return moving; }
		void advance(double seconds);
		double frequency() const { return at; }
		double velocity() const { return strength; }

	private:
		bool moving = false;
		int holes = 1;
		double origin = 440.0, target = 440.0, at = 440.0;
		double before = 0.0, after = 0.0, strength = 0.0;
		double elapsed = 0.0, lasts = 0.0;
	};
}
