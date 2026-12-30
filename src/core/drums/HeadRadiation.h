// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The pressure a drum sends far away is rho / (4 pi r) times the acceleration of the volume it pushes out (Morse &
	// Ingard, Theoretical Acoustics, ch. 7). The modes already carry their volume (LoadedHead): here is the acceleration,
	// against the velocity that would radiate as much at ka = 1.
	class HeadRadiation
	{
	public:
		void configure(double radius, double sampleRate) { scale = radius * sampleRate / SPEED_OF_SOUND; }
		void reset() { last = 0.0; }
		bool enabled() const { return scale > 0.0; }
		void shift(double velocity) { last += velocity; } // the head has become another one, which pushes as much air at another speed
		double tick(double velocity)
		{
			const double pressure = scale * (velocity - last);
			last = velocity;
			return pressure;
		}

	private:
		double scale = 0.0, last = 0.0;
	};
}
