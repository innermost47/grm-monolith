// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FoldSlices.hpp"

namespace instrument
{
	// The inner loops of SlicedFolds, four slices at a time, the same to the last bit whatever the processor (as ModalKernels).
	struct FoldKernels
	{
		void (*move)(FoldSlices &fold, const GlottisSlices &between, const FoldStep &step);
		double (*area)(const double *half); // of the slit those edges leave, over twice the length of a slice

		static const FoldKernels &get() { return *best; }
		static const FoldKernels &narrow();
		static const FoldKernels *wide(); // nullptr where there is none

	private:
		static const FoldKernels *const best;
	};
}
