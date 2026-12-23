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
		struct Four
		{
			__m256d all;
			static Four of(double x) { return {_mm256_set1_pd(x)}; }
			static Four load(const double *p) { return {_mm256_loadu_pd(p)}; }
			void store(double *p) const { _mm256_storeu_pd(p, all); }
			double gather() const
			{
				const __m128d pair = _mm_add_pd(_mm256_castpd256_pd128(all), _mm256_extractf128_pd(all, 1));
				return _mm_cvtsd_f64(_mm_add_sd(pair, _mm_unpackhi_pd(pair, pair)));
			}
			friend Four operator+(Four a, Four b) { return {_mm256_add_pd(a.all, b.all)}; }
			friend Four operator-(Four a, Four b) { return {_mm256_sub_pd(a.all, b.all)}; }
			friend Four operator*(Four a, Four b) { return {_mm256_mul_pd(a.all, b.all)}; }
		};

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
