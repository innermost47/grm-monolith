// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/simd/ModalKernels.h"

#if defined(_M_X64) || defined(__x86_64__)
#include <emmintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif
#define GRM_X64 1
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
#endif

namespace instrument
{
	namespace
	{
#if GRM_X64
		struct Four
		{
			__m128d low, high;
			static Four of(double x) { return {_mm_set1_pd(x), _mm_set1_pd(x)}; }
			static Four load(const double *p) { return {_mm_loadu_pd(p), _mm_loadu_pd(p + 2)}; }
			void store(double *p) const
			{
				_mm_storeu_pd(p, low);
				_mm_storeu_pd(p + 2, high);
			}
			double gather() const
			{
				const __m128d pair = _mm_add_pd(low, high);
				return _mm_cvtsd_f64(_mm_add_sd(pair, _mm_unpackhi_pd(pair, pair)));
			}
			friend Four operator+(Four a, Four b) { return {_mm_add_pd(a.low, b.low), _mm_add_pd(a.high, b.high)}; }
			friend Four operator-(Four a, Four b) { return {_mm_sub_pd(a.low, b.low), _mm_sub_pd(a.high, b.high)}; }
			friend Four operator*(Four a, Four b) { return {_mm_mul_pd(a.low, b.low), _mm_mul_pd(a.high, b.high)}; }
		};
#elif defined(__aarch64__) || defined(_M_ARM64)
		struct Four
		{
			float64x2_t low, high;
			static Four of(double x) { return {vdupq_n_f64(x), vdupq_n_f64(x)}; }
			static Four load(const double *p) { return {vld1q_f64(p), vld1q_f64(p + 2)}; }
			void store(double *p) const
			{
				vst1q_f64(p, low);
				vst1q_f64(p + 2, high);
			}
			double gather() const { return vaddvq_f64(vaddq_f64(low, high)); }
			friend Four operator+(Four a, Four b) { return {vaddq_f64(a.low, b.low), vaddq_f64(a.high, b.high)}; }
			friend Four operator-(Four a, Four b) { return {vsubq_f64(a.low, b.low), vsubq_f64(a.high, b.high)}; }
			friend Four operator*(Four a, Four b) { return {vmulq_f64(a.low, b.low), vmulq_f64(a.high, b.high)}; }
		};
#else
		struct Four
		{
			double x[4];
			static Four of(double v) { return {{v, v, v, v}}; }
			static Four load(const double *p) { return {{p[0], p[1], p[2], p[3]}}; }
			void store(double *p) const
			{
				for (int i = 0; i < 4; ++i)
					p[i] = x[i];
			}
			double gather() const { return (x[0] + x[2]) + (x[1] + x[3]); }
			friend Four operator+(Four a, Four b) { return {{a.x[0] + b.x[0], a.x[1] + b.x[1], a.x[2] + b.x[2], a.x[3] + b.x[3]}}; }
			friend Four operator-(Four a, Four b) { return {{a.x[0] - b.x[0], a.x[1] - b.x[1], a.x[2] - b.x[2], a.x[3] - b.x[3]}}; }
			friend Four operator*(Four a, Four b) { return {{a.x[0] * b.x[0], a.x[1] * b.x[1], a.x[2] * b.x[2], a.x[3] * b.x[3]}}; }
		};
#endif

#include "core/simd/ModalLoops.inl"

		// AVX, by the processor and by the system that must keep its registers.
		bool fourAtOnce()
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

	const ModalKernels &ModalKernels::narrow() { return KERNELS; }

	const ModalKernels *const ModalKernels::best = wide() != nullptr && fourAtOnce() ? wide() : &narrow();
}
