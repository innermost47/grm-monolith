// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/AirwayLoad.h"
#include "core/player/NasalValve.h"
#include "core/player/voice/Turbulence.h"

namespace instrument
{
	// A nose, from the soft palate to the nostrils. Air that hurries through the nostrils hisses there, and the passages
	// behind them ring with it: a sniff.
	class Nose
	{
	public:
		explicit Nose(unsigned seed) : hiss(seed) {}
		void reset();
		void tune(int person, double sampleRate);
		double impedance() const { return passages.impedance(); }
		double pressure() { return passages.pressure() - passages.crossImpedance() * push; } // as AirwayLoad
		void advance(double flow); // m^3/s from the soft palate, negative when it comes in
		double resistance() const { return valve.resistance(narrowed); } // Pa over the square of a flow, m^3/s
		double radiated() const { return passages.radiated(); } // Pa, a metre in front of the nostrils

	private:
		void shape(); // solves the air again for wings that have moved
		static constexpr int SHAPE_SAMPLES = 32;
		AirwayLoad passages;
		Turbulence hiss;
		NasalValve valve;
		double dt = 1.0 / 48000.0, nostrils = 1e-4, slim = 1.0; // s, m^2, -
		int who = 0, waited = 0;
		double narrowed = 1.0, shaped = 0.0; // the wings of the nose, sucked in by the air they let through
		double push = 0.0; // of the hiss on the air at the nostrils, summed over time, Pa.s
	};
}
