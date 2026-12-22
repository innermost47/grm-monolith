// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One breath in, as a movement: the chest starts from rest, gathers speed and slows down again. Limbs move so as to be
	// jerked the least (Flash & Hogan, "The coordination of arm movements", Journal of Neuroscience 5, 1985); that a chest
	// does too is an assumption.
	class Inhalation
	{
	public:
		static constexpr double PEAK = 1.875; // the fastest flow of such a movement, over its mean
		void begin(double volume, double seconds); // m^3
		void stop() { done = 1.0; }
		bool going() const { return done < 1.0; }
		double next(double dt); // m^3/s

	private:
		double mean = 0.0, pace = 0.0, done = 1.0; // m^3/s, 1/s, share of its time
	};
}
