// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/simd/FoldKernels.h"
#include "core/simd/FourTarget.h"
#include "core/simd/WideProcessor.h"

namespace instrument
{
	namespace
	{
#include "core/simd/FourNarrow.inl"

#include "core/simd/FoldLoops.inl"
	}

	const FoldKernels &FoldKernels::narrow() { return KERNELS; }

	const FoldKernels *const FoldKernels::best = wide() != nullptr && WideProcessor::here() ? wide() : &narrow();
}
