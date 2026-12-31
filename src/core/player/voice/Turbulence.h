// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>

namespace instrument
{
	// The noise of air forced through a narrow place. It grows as the cube of its speed and the root of the opening
	// (Stevens, "Airflow and turbulence noise for fricative and stop consonants", JASA 50, 1971), past the Reynolds number
	// where a jet breaks up.
	class Turbulence
	{
	public:
		explicit Turbulence(unsigned seed) : random(seed) {}
		void reset() { pressure = 0.0; }
		// Pa, for m^3/s through m^2. A slit is `slim` times narrower than a round hole of its area.
		double next(double flow, double area, double dt, double slim = 1.0, double thin = 1.0);

	private:
		double pressure = 0.0;
		std::minstd_rand random;
		std::normal_distribution<double> gauss;
	};
}
