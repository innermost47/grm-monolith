// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Four doubles side by side, on any processor: included inside an anonymous namespace, after FourTarget.h.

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
	friend Four operator/(Four a, Four b) { return {_mm_div_pd(a.low, b.low), _mm_div_pd(a.high, b.high)}; }
	friend Four larger(Four a, Four b) { return {_mm_max_pd(a.low, b.low), _mm_max_pd(a.high, b.high)}; }
	friend Four smaller(Four a, Four b) { return {_mm_min_pd(a.low, b.low), _mm_min_pd(a.high, b.high)}; }
	friend Four root(Four a) { return {_mm_sqrt_pd(a.low), _mm_sqrt_pd(a.high)}; }
	friend Four choose(Four test, Four yes, Four no) // yes where the test is above zero
	{
		const __m128d low = _mm_cmpgt_pd(test.low, _mm_setzero_pd()), high = _mm_cmpgt_pd(test.high, _mm_setzero_pd());
		return {_mm_or_pd(_mm_and_pd(low, yes.low), _mm_andnot_pd(low, no.low)), _mm_or_pd(_mm_and_pd(high, yes.high), _mm_andnot_pd(high, no.high))};
	}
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
	friend Four operator/(Four a, Four b) { return {vdivq_f64(a.low, b.low), vdivq_f64(a.high, b.high)}; }
	friend Four larger(Four a, Four b) { return {vmaxq_f64(a.low, b.low), vmaxq_f64(a.high, b.high)}; }
	friend Four smaller(Four a, Four b) { return {vminq_f64(a.low, b.low), vminq_f64(a.high, b.high)}; }
	friend Four root(Four a) { return {vsqrtq_f64(a.low), vsqrtq_f64(a.high)}; }
	friend Four choose(Four test, Four yes, Four no) // yes where the test is above zero
	{
		return {vbslq_f64(vcgtzq_f64(test.low), yes.low, no.low), vbslq_f64(vcgtzq_f64(test.high), yes.high, no.high)};
	}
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
	friend Four operator/(Four a, Four b) { return {{a.x[0] / b.x[0], a.x[1] / b.x[1], a.x[2] / b.x[2], a.x[3] / b.x[3]}}; }
	friend Four larger(Four a, Four b) { return each(a, b, [](double p, double q) { return p > q ? p : q; }); }
	friend Four smaller(Four a, Four b) { return each(a, b, [](double p, double q) { return p < q ? p : q; }); }
	friend Four root(Four a) { return {{std::sqrt(a.x[0]), std::sqrt(a.x[1]), std::sqrt(a.x[2]), std::sqrt(a.x[3])}}; }
	friend Four choose(Four t, Four yes, Four no) // yes where the test is above zero
	{
		return {{t.x[0] > 0.0 ? yes.x[0] : no.x[0], t.x[1] > 0.0 ? yes.x[1] : no.x[1], t.x[2] > 0.0 ? yes.x[2] : no.x[2], t.x[3] > 0.0 ? yes.x[3] : no.x[3]}};
	}
	template <typename Pick>
	static Four each(Four a, Four b, Pick pick) { return {{pick(a.x[0], b.x[0]), pick(a.x[1], b.x[1]), pick(a.x[2], b.x[2]), pick(a.x[3], b.x[3])}}; }
};
#endif
