// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/DelayBuffer.h"

namespace instrument
{
	// Schroeder all-pass filter (z^-M - g) / (1 - g z^-M): flat magnitude, smeared phase. In series, they turn an
	// impulse into a dense burst before it reaches a reverberation network.
	class AllpassDiffuser
	{
	public:
		// Allocates the delay line (never on the audio thread), then resets.
		void prepare(int delaySamples);
		void reset();
		double process(double x, double gain);

	private:
		DelayBuffer buffer;
		int delay = 1;
	};
}
