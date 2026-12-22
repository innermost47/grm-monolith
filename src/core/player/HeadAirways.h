// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/AirwayLoad.h"
#include "core/player/Nose.h"

namespace instrument
{
	// The air over the glottis: the mouth, and the nose behind the soft palate. The air in that door is a mass between
	// them, whose jet wears it out as the door shuts; then the nose is out of the way. The glottis meets both as one load, as it does an AirwayLoad.
	class HeadAirways
	{
	public:
		explicit HeadAirways(unsigned seed) : nose(seed) {}
		void reset();
		void tune(const AirwayModes &mouth, int person, double opening, double sampleRate); // m^2
		double impedance() const { return mouth.impedance() + lips - (open ? (mouth.crossImpedance() + lips) * share : 0.0); }
		double pressure();
		void advance(double flow);
		double nasalFlow() const { return through; }						// m^3/s, out of the mouth into the nose
		double nasalSound() const { return open ? nose.radiated() : 0.0; } // Pa, a metre in front of the nostrils

	private:
		AirwayLoad mouth;
		Nose nose;
		bool open = false;
		double mass = 0.0, loss = 0.0, resistance = 0.0, lips = 0.0, lipLoss = 0.0, share = 0.0; // of the air in the door over half a sample, its jet and the one at the lips; its flow for one of the glottis
		double through = 0.0, coming = 0.0, push = 0.0, out = 0.0;
	};
}
