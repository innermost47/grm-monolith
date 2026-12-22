// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/voice/AirwayLoad.h"
#include "core/voice/VocalFolds.h"
#include "models/Singer.hpp"

namespace instrument
{
	// One singer from the lungs to the back of the mouth: the breath pushes the folds apart, their own tension and the
	// air's draught bring them back. Nothing plays a pulse: the pitch, the opening and the closing come from that
	// struggle, and the tract leans on it. The singer hears the pitch and adjusts the tension.
	class Larynx
	{
	public:
		explicit Larynx(unsigned seed) : random(seed) {}
		void start(int singer, double sampleRate);
		// The mouth as it now stands.
		void shape(const AirwayModes &tract);
		// How the note is sung: the pitch aimed at (Hz), the breath against the least that makes a voice, half the gap
		// left behind the folds (m) and the leak between the arytenoids (m^2).
		void sing(double hz, double breath, double gap, double leak);
		// The ventricular folds, above the vocal ones, brought near the airway: `rate` is their own frequency against the
		// note's (0: they stay apart), `apart` half the distance left between them (m).
		void constrict(double rate, double apart);
		// `bend` around the note (vibrato), `support` the breath's own envelope 0..1. The flow into the tract, m^3/s.
		double next(double bend, double support);

	private:
		void listen(double wanted);
		int who = SingerMan;
		double dt = 1.0 / 48000.0;
		AirwayLoad mouth, lungs;
		VocalFolds folds, ventricular;
		bool constricted = false;
		double note = 0.0, lungPressure = 0.0, targetPressure = 0.0, opening = 0.0;
		double tension = 1.0; // of the folds' own frequency, to reach the note
		double flow = 0.0, turbulence = 0.0;
		double middle = 0.0, last = 0.0, clock = 0.0, crossed[3] = {};
		int periods = 0;
		std::minstd_rand random;
		std::normal_distribution<double> gauss;
	};
}
