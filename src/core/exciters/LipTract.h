// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/topologies/VocalTractTopology.h"

namespace instrument
{
	// The glottis and lungs share one pressure drop with the vocal cavities.
	// At the lips that drop is history() + impedance() * flow.
	class LipTract
	{
	public:
		LipTract();
		void reset();
		void tune(double vowel, double rate);
		double history();
		double aspiration(double jet);
		double impedance() const { return LIPS_TRACT_GAIN * resistance; }
		void advance(double flow);

	private:
		static constexpr int count = VocalTractTopology::FORMANT_COUNT;
		double g[count]{}, loss[count]{}, inv[count]{}, weight[count]{};
		double band[count]{}, low[count]{}, jetBand[count]{}, jetLow[count]{};
		double step(int k, double pressure, double &current, double &charge) const;
		double lungState = 0.0, lungGain = 0.0, resistance = 0.0, past = 0.0;
		double lastVowel = -1.0, lastRate = 0.0;
	};
}
