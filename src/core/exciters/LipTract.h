// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/topologies/VocalTractTopology.h"
#include "models/MouthCavities.hpp"

namespace instrument
{
	// The glottis and lungs share one pressure drop with the vocal cavities.
	// At the lips that drop is history() + impedance() * flow.
	class LipTract
	{
	public:
		LipTract();
		void reset();
		void tune(double vowel, double rate, bool didgeridoo = false, double mouth = LIPS_MOUTH_DEFAULT);
		// The cavities at this tongue position (0..1) and mouth size (0..1).
		static MouthCavities cavities(double vowel, double mouth, bool didgeridoo);
		double history(double sourcePressure = 0.0);
		double aspiration(double jet);
		double impedance() const { return LIPS_TRACT_GAIN * resistance; }
		void advance(double flow);

	private:
		static constexpr int count = VocalTractTopology::FORMANT_COUNT;
		int active = count;
		double g[count]{}, loss[count]{}, inv[count]{}, weight[count]{};
		double band[count]{}, low[count]{}, jetBand[count]{}, jetLow[count]{};
		double step(int k, double pressure, double &current, double &charge) const;
		double source = 0.0;
		double lungState = 0.0, lungGain = 0.0, resistance = 0.0, past = 0.0;
		double lastVowel = -1.0, lastRate = 0.0, lastMouth = -1.0;
	};
}
