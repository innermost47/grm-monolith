// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"

namespace instrument
{
	// Acoustics shared by every air column (open tube, closed tube, cone).
	class AirColumn
	{
	public:
		// End correction of an unflanged open end, 0.6133 a (Levine & Schwinger, Phys. Rev. 73, 1948).
		static double endCorrection(double radius);

		// Amplitude decay rate (1/s) from viscous and thermal losses at the walls,
		// alpha = 2.95e-5 sqrt(f) / a per metre (Fletcher & Rossing, §8.2), times the speed of sound.
		static double wallDecay(double frequency, double radius);

		// The same for the sound that leaves by an open end of a tube of that length (Levine & Schwinger 1948).
		static double bellDecay(double frequency, double radius, double length);

		// The same through a row of open holes, that a wave passes by above their cutoff (Benade, Fundamentals of Musical Acoustics, 1976).
		static double holesDecay(double frequency, double cutoff, double length);

		// What the open holes and the bell of a reed instrument let out of a flow at that frequency: the low sounds stay inside, those past the
		// cutoff all leave. 1 for another body.
		static double radiated(const BodyModuleParams &params, double frequency);

		// How many modes a body needs: lips feel and feed a bore up to the end of hearing.
		static int modes(const BodyModuleParams &params);
		// All of its own.
		static double decay(const BodyModuleParams &params, double frequency, double length);

		// Characteristic impedance of a bore of radius a, as a mechanical impedance rho c S (N.s/m),
		// so it compares with the impedances of solid bodies.
		static double impedance(double radius);

		// Mass of the air in a bore of radius a and length L.
		static double mass(double radius, double length);
	};
}
