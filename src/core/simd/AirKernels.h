// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirSlices.hpp"

namespace instrument
{
	// The inner loops of AirTube, four slices at a time, the same to the last bit whatever the processor (as ModalKernels).
	struct AirKernels
	{
		void (*crossMouth)(MouthSlices &mouth, const MouthStep &step); // every flow but the first and the last; the last is left to be put right
		void (*crossStill)(StillSlices &still, double lag);
		MouthSums (*yieldMouth)(MouthSlices &mouth, const MouthStep &step); // the walls, then the pressures, then where the walls go
		void (*fillStill)(StillSlices &still, double dt);

		static const AirKernels &get() { return *best; }
		static const AirKernels &narrow();
		static const AirKernels *wide(); // nullptr where there is none

	private:
		static const AirKernels *const best;
	};
}
