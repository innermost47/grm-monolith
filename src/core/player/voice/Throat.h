// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/player/AirwayLoad.h"
#include "core/player/Ear.h"
#include "core/player/voice/OnsetGrip.h"
#include "core/player/voice/SlicedFolds.h"
#include "core/player/voice/Turbulence.h"
#include "models/winds/Singer.hpp"
#include "models/winds/ThroatHold.hpp"

namespace instrument
{
	// The throat of someone who speaks, between the lungs and the air of the mouth (AirTube). As a Larynx, nothing plays a pulse: the breath pushes the
	// folds apart, their tension and the draught bring them back. Its folds are strings in slices, and are no twins; air also leaks behind them
	// and hisses there by itself; two more pairs of folds above them can be drawn in, and beat, for whoever growls.
	class Throat
	{
	public:
		explicit Throat(unsigned seed) : hiss(seed), sigh(seed + 2), rasp(seed + 3) {}
		void start(int person, double sampleRate);
		void ready(); // about to sing, after a silence
		// How the note is sung: once a millisecond.
		void sing(const ThroatHold &hold);
		double threshold() const; // Pa, the least that makes a voice on that note
		// `above`: the pressure over the folds for no flow (Pa), `impedance` what it answers a flow with. `bend` around the note (vibrato),
		// `push` from the lungs (Pa), `nerve` what the nerves do to the muscles of the folds, on the frequency, unknown to the ear until
		// it hears it. The folds move aside while the singer is `inhaling`. The flow into the mouth, m^3/s.
		double pass(double above, double impedance, double bend, double push, double nerve, bool inhaling);
		bool closed() const; // the folds are back in the airway, ready for the breath
		double below() const { return beating; } // Pa, what the folds make beat in the windpipe
		double tuned() const { return tension; }

	private:
		// A pair of folds that is not always there.
		struct Curtain
		{
			SlicedFolds folds;
			bool drawn = false;
			double apart = 0.0, goal = 0.0; // m, half of what lies between them, and where that goes
			void draw(bool wanted, double nearer, double open);
			void slide(double moved, double open);
		};
		void listen(double wanted);
		int who = SingerMan;
		double dt = 1.0 / 192000.0;
		AirwayLoad windpipe;
		SlicedFolds folds;
		// Another pair beside the first, which comes and goes little by little.
		struct Pair { SlicedFolds folds; double there = 0.0, ratio = 1.0; };
		std::array<Pair, VoiceFlesh::MOST_PAIRS - 1> others;
		double beating = 0.0;
		Curtain ventricular, rim;
		ThroatHold held;
		bool fresh = true; // nothing has been sung since start(): the throat takes its shape at once
		double aside = 0.0, behind = 0.0, opening = 0.0, tension = 1.0, flow = 0.0, scraped = 0.0;
		Ear ear;
		OnsetGrip grip;
		Turbulence hiss, sigh, rasp; // between the folds, between the cartilages behind them, and where the folds above shut the way
	};
}
