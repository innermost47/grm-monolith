// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/AirwayLoad.h"

namespace instrument
{
	// The air over the glottis: the mouth, and the nose behind the soft palate. The air in that door is a mass between
	// them; shut, the nose is out of the way. The glottis meets both as one load, as it does an AirwayLoad.
	class HeadAirways
	{
	public:
		void reset();
		void tune(const AirwayModes &mouth, const AirwayModes &nose, double opening, double sampleRate); // m^2
		double impedance() const { return open ? mouth.impedance() - mouth.crossImpedance() * share : mouth.impedance(); }
		double pressure();
		void advance(double flow);
		double nasalFlow() const { return through; }						// m^3/s, out of the mouth into the nose
		double nasalSound() const { return open ? nose.radiated() : 0.0; } // Pa, a metre in front of the nostrils

	private:
		AirwayLoad mouth, nose;
		bool open = false;
		double mass = 0.0, share = 0.0; // of the air in the door over half a sample; its flow for one of the glottis
		double through = 0.0, coming = 0.0, push = 0.0;
	};
}
