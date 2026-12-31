// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/Ear.h"
#include "core/player/HeadAirways.h"
#include "core/player/voice/VocalFolds.h"
#include "models/winds/Singer.hpp"

namespace instrument
{
	// One singer's throat, between the lungs and the back of the mouth: the breath pushes the folds apart, their own tension and the
	// air's draught bring them back. Nothing plays a pulse: the pitch, the opening and the closing come from that
	// struggle, and the tract leans on it. The singer hears the pitch and adjusts the tension.
	class Larynx
	{
	public:
		explicit Larynx(unsigned seed) : head(seed + 1), hiss(seed) {}
		void start(int singer, double sampleRate);
		void ready(); // about to sing, after a silence
		// The mouth as it now stands, and the soft palate open by so much (m^2).
		void shape(const AirwayModes &tract, double velum = 0.0);
		// How the note is sung: the pitch aimed at (Hz), half the gap left behind the folds (m) and the leak between the
		// arytenoids (m^2). `size`: that of the folds, over what the person was born with.
		void sing(double hz, double gap, double leak, double size = 1.0);
		double threshold() const; // Pa, the least that makes a voice on that note
		// The ventricular folds, above the vocal ones, brought near the airway: `rate` is their own frequency against the
		// note's (0: they stay apart), `apart` half the distance left between them (m).
		void constrict(double rate, double apart);
		// `bend` around the note (vibrato), `push` from the lungs (Pa). The folds move aside while the singer is
		// `inhaling`. The flow into the tract, m^3/s.
		double next(double bend, double push, bool inhaling);

		// The same into any air: `above` is its pressure for no flow (Pa), `impedance` what it answers a flow with.
		double pass(double above, double impedance, double bend, double push, bool inhaling);

		bool closed() const; // the folds are back in the airway, ready for the breath
		const HeadAirways &above() const { return head; }

	private:
		void listen(double wanted);
		int who = SingerMan;
		double dt = 1.0 / 48000.0;
		HeadAirways head;
		AirwayLoad windpipe;
		VocalFolds folds, ventricular;
		bool constricted = false, fresh = true; // nothing has been sung since start(): the throat takes its shape at once
		double note = 0.0, aside = 0.0, large = 1.0;
		double behind = 0.0, parting = 0.0; // m, half the gap left behind the folds, and where it goes
		double squeeze = 0.0, squeezing = 0.0; // m, half of what is left between the ventricular folds, and where they go
		double opening = 0.0, leaking = 0.0;   // m^2, the same for the leak
		double tension = 1.0; // of the folds' own frequency, to reach the note
		double flow = 0.0;
		Ear ear;
		Turbulence hiss;
	};
}
