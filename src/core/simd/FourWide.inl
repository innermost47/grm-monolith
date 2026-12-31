// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Four doubles in one register, for the files that only run where there are such: included inside an anonymous namespace.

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
	friend Four operator/(Four a, Four b) { return {_mm256_div_pd(a.all, b.all)}; }
	friend Four larger(Four a, Four b) { return {_mm256_max_pd(a.all, b.all)}; }
	friend Four smaller(Four a, Four b) { return {_mm256_min_pd(a.all, b.all)}; }
	friend Four root(Four a) { return {_mm256_sqrt_pd(a.all)}; }
	friend Four choose(Four test, Four yes, Four no) // yes where the test is above zero
	{
		return {_mm256_blendv_pd(no.all, yes.all, _mm256_cmp_pd(test.all, _mm256_setzero_pd(), _CMP_GT_OQ))};
	}
};
