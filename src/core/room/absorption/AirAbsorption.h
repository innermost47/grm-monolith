// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Atmospheric absorption of sound (ISO 9613-1:1993) in still air at 20 degC, 50 % relative humidity, 1 atm.
	class AirAbsorption
	{
	public:
		// Pure-tone level attenuation, dB per metre.
		static double decibelsPerMetre(double frequency);
		// Intensity attenuation coefficient m, 1/m: the 4mV term of the reverberation time (Kuttruff, Room Acoustics).
		static double intensityCoefficient(double frequency);
	};
}
