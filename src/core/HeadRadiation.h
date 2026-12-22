// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// What reaches the air from a drum head: below a corner it loses 6 dB per octave of its velocity, p ~ jx / (1 + jx).
	// A source of radius a has it at ka = 1 (pulsating sphere: Morse & Ingard, Theoretical Acoustics, ch. 7). Waves
	// slower than sound cancel each other but for the volume the head sweeps, about 1 / (k a) for its n-th mode: there
	// the pressure stops growing at its first mode (Drums::radiationCorner).
	class HeadRadiation
	{
	public:
		void configure(double cornerHz, double sampleRate)
		{
			keep = cornerHz > 0.0 ? std::exp(-2.0 * PI * cornerHz / sampleRate) : 1.0;
		}
		void reset() { slow = 0.0; }
		bool enabled() const { return keep < 1.0; }
		double tick(double velocity)
		{
			slow = keep * slow + (1.0 - keep) * velocity;
			return velocity - slow;
		}

	private:
		double keep = 1.0, slow = 0.0;
	};
}
