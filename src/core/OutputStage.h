// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The master stage: a gentle program compressor, an asymmetric tube-like saturation (warm even harmonics)
	// and a soft ceiling. By construction the output never reaches full scale: it approaches the ceiling
	// asymptotically, so the instrument can brush against distortion without ever clipping.
	class OutputStage
	{
	public:
		void prepare(double sampleRate);
		// Clears the compressor and DC filter state (the audio thread's safety net uses it).
		void reset();
		void process(double inLeft, double inRight, double &outLeft, double &outRight);

	private:
		double saturate(double x) const;
		static double ceiling(double x);

		double attack = 0.0;
		double release = 0.0;
		double envelope = 0.0;
		double dcCoefficient = 0.0;
		double dcInput[2] = {0.0, 0.0};
		double dcOutput[2] = {0.0, 0.0};
	};
}
