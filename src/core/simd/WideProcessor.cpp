// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/simd/WideProcessor.h"
#include "core/simd/FourTarget.h"

namespace instrument
{
	// AVX, by the processor and by the system that must keep its registers.
	bool WideProcessor::here()
	{
#if GRM_X64 && defined(_MSC_VER) && !defined(__clang__)
		int info[4];
		__cpuid(info, 1);
		constexpr int SAVED = 1 << 27, AVX = 1 << 28;
		return (info[2] & SAVED) != 0 && (info[2] & AVX) != 0 && (_xgetbv(0) & 6) == 6;
#elif GRM_X64
		return __builtin_cpu_supports("avx");
#else
		return false;
#endif
	}
}
