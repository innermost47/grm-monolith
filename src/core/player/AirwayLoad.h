// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/AirwayModes.hpp"

namespace instrument
{
	// The air of a tube as the glottis feels it: the pressure its resonances send back, sample after sample. The flow of
	// the coming sample acts on it at once, through `impedance` (trapezoidal rule): the glottis solves both together.
	class AirwayLoad
	{
	public:
		void reset();
		void tune(const AirwayModes &modes, double sampleRate);
		double impedance() const { return resistance; } // Pa.s/m^3
		double pressure();								// Pa, were the coming flow null
		void advance(double flow);

	private:
		int count = 0;
		double gain[AIRWAY_MODES] = {}, inverse[AIRWAY_MODES] = {}, keep[AIRWAY_MODES] = {}, spring[AIRWAY_MODES] = {};
		double state[AIRWAY_MODES] = {}, speed[AIRWAY_MODES] = {}, coming[AIRWAY_MODES] = {};
		double half = 0.0, resistance = 0.0, previous = 0.0;
	};
}
