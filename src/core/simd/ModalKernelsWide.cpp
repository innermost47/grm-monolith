// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The loops of ModalKernels for processors that hold four doubles in one register. MSVC compiles this file, and it alone, with
// /arch:AVX (CMakeLists.txt); the others are told here. Nothing shared with the rest of the program may be compiled in it.
#include "core/simd/ModalKernels.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>
#if defined(__clang__)
#pragma clang attribute push(__attribute__((target("avx"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("avx")
#endif

namespace instrument
{
	namespace
	{
#include "core/simd/FourWide.inl"

#include "core/simd/ModalLoops.inl"
	}

	const ModalKernels *ModalKernels::wide() { return &KERNELS; }
}

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
#else
namespace instrument
{
	const ModalKernels *ModalKernels::wide() { return nullptr; }
}
#endif
