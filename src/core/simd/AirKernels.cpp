// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/simd/AirKernels.h"
#include "core/player/voice/AirwayConstants.hpp"
#include "core/simd/FourTarget.h"
#include "core/simd/WideProcessor.h"

namespace instrument
{
	namespace
	{
#include "core/simd/FourNarrow.inl"

#include "core/simd/AirLoops.inl"
	}

	const AirKernels &AirKernels::narrow() { return KERNELS; }

	const AirKernels *const AirKernels::best = wide() != nullptr && WideProcessor::here() ? wide() : &narrow();
}
