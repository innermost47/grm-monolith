// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/AbsorptionFilter.h"
#include "core/DelayBuffer.h"
#include "core/GlidingValue.h"
#include "models/LineLoss.hpp"

namespace instrument
{
	// A delay that loses, at every frequency, what its length takes in the room (Jot's absorbent delay): read at a
	// smoothed, fractional length, through its loss for one pass. Lengths and gains glide, so the solver may change
	// them while it runs.
	class AbsorbentDelay
	{
	public:
		// Allocates `capacity` samples (never on the audio thread); lengths are held within [minLength, capacity].
		void prepare(int capacity, double minLength);
		// Silences the delay and sets its glides at these values, without allocating.
		void reset(double length, double lossGain);
		// Sets its glides at these values: for a delay that holds nothing audible.
		void settle(double length, double lossGain);
		// The sample written `length` samples ago, through its loss. Call once per sample, before write().
		double read(double length, const LineLoss &loss);
		void write(double x);

	private:
		DelayBuffer buffer;
		double shortest = 1.0;
		GlidingValue smoothedLength, smoothedGain;
		AbsorptionFilter filter;
	};
}
