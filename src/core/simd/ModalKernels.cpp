// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/simd/ModalKernels.h"

#include "core/simd/FourTarget.h"
#include "core/simd/WideProcessor.h"

namespace instrument
{
	namespace
	{
#include "core/simd/FourNarrow.inl"

#include "core/simd/ModalLoops.inl"
	}

	const ModalKernels &ModalKernels::narrow() { return KERNELS; }

	const ModalKernels *const ModalKernels::best = wide() != nullptr && WideProcessor::here() ? wide() : &narrow();
}
