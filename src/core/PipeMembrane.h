// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The film glued over a hole of a dizi (dimo): the air of the pipe pushes it and it radiates beside the pipe. It
	// stiffens as it stretches (a Duffing oscillator, as Tsai 2003 models it), so a loud note grows new harmonics
	// where a soft one only rings the film. The pipe does not feel it: its maker tunes it with the film on.
	class PipeMembrane
	{
	public:
		// Between a bore of `radius` sounding at `frequency` and the outside. `loud`: the speed a jet asks of the air in a loud note, in the
		// bank's units, which are not those of a real flute. Keeps the film's motion.
		void tune(double radius, double frequency, double loud, double sampleRate);
		// `air`: the squeeze of the air under the film, times the speed of sound. Returns the velocity the pipe's own
		// mouth would need to be as loud, at the note's frequency. Both in the bank's units.
		double tick(double air);
		bool enabled() const { return radiated > 0.0; }
		void reset() { *this = {}; }

	private:
		double x = 0.0, previous = 0.0; // m
		double dt = 0.0, inertia = 0.0, resistance = 0.0, stiffness = 0.0;
		double push = 0.0;	   // N on the film per unit of `air`
		double radiated = 0.0; // the film's acceleration (m/s^2) to the mouth's velocity (bank)
	};
}
