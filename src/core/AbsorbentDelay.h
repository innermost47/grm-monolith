// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/AbsorptionFilter.h"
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
		// The sample written `length` samples ago, through its loss. Call once per sample, before write().
		double read(double length, const LineLoss &loss);
		void write(double x);

	private:
		std::vector<double> buffer;
		int pos = 0;
		double shortest = 1.0;
		double smoothedLength = 0.0;
		double smoothedGain = 0.0;
		AbsorptionFilter filter;
	};
}
