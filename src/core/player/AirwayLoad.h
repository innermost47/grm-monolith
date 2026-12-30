// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayModes.hpp"

namespace instrument
{
	// The air of a tube as what blows into it feels it: the pressure its resonances send back, sample after sample. The flow
	// of the coming sample acts on it at once, through its impedances (trapezoidal rule): whoever blows solves both
	// together. A mouth has a second door, the soft palate, by which air leaves for the nose.
	class AirwayLoad
	{
	public:
		void reset();
		void tune(const AirwayModes &modes, double sampleRate);
		double impedance() const { return resistance; } // Pa.s/m^3
		double sideImpedance() const { return sideResistance; }
		double crossImpedance() const { return crossResistance; } // the pressure at one door for a flow at the other
		double pressure();								// Pa, were the coming flows null
		double sidePressure() const { return side; }	// the same at the second door, once pressure() is known
		void advance(double flow, double leaving = 0.0); // in at the first door, out by the second
		double radiated() const;						// Pa, a metre away

	private:
		int count = 0;
		double gain[AIRWAY_MODES] = {}, door[AIRWAY_MODES] = {}, inverse[AIRWAY_MODES] = {}, keep[AIRWAY_MODES] = {}, spring[AIRWAY_MODES] = {};
		double out[AIRWAY_MODES] = {};
		double state[AIRWAY_MODES] = {}, speed[AIRWAY_MODES] = {}, coming[AIRWAY_MODES] = {}, held[AIRWAY_MODES] = {}, heldAside[AIRWAY_MODES] = {};
		double follow = 0.0, steady = 0.0, steadyLeft = 0.0; // the slow part of both flows
		double half = 0.0, resistance = 0.0, unseen = 0.0, sideResistance = 0.0, crossResistance = 0.0;
		double previous = 0.0, left = 0.0, side = 0.0;
	};
}
