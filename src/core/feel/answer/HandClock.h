// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// The two hands of a musician. Nothing is drawn by lot: a stroke is late when its hand has just struck hard, far from there, or when it
	// is a light one; a rested hand is a little early. The same phrase gives the same playing. Seconds.
	class HandClock
	{
	public:
		void rest() { *this = {}; }
		// How far from its place the stroke lands. `head`: which of his instruments; `landing`: where on it, 0 to 1.
		double strike(double at, double force, int head, double landing);

	private:
		static constexpr double LONG_AGO = -1.0e6;
		struct Hand
		{
			double at = LONG_AGO, force = 0.0, landing = 0.0;
			int head = -1;
		};
		std::array<Hand, 2> hands;
		double last = LONG_AGO, away = 0.0; // of the last stroke
		int with = -1;						// and the hand that gave it
	};
}
