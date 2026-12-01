// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ResonatorBank.h"
#include <algorithm>
#include <cmath>
#include "core/topologies/TopologyRegistry.h"
#include "models/ModeBuffer.hpp"

namespace instrument
{
	void ResonatorBank::reset()
	{
		count = 0;
		for (int k = 0; k < MODES_PER_MODULE; ++k)
		{
			q[k] = q1[k] = 0.0;
			a1[k] = a2[k] = b[k] = 0.0;
			at_e[k] = at_p[k] = at_p_cur[k] = 0.0;
		}
	}

	double ResonatorBank::bodyLossMultiplier(int body, int k)
	{
		switch (body)
		{
		case 1:
			return (k <= DREADNOUGHT_LOW_MODES) ? DREADNOUGHT_LOW_LOSS : DREADNOUGHT_HIGH_LOSS;
		case 2:
			return (k <= ARCHTOP_LOW_MODES) ? ARCHTOP_LOW_LOSS : ARCHTOP_HIGH_LOSS;
		case 3:
			return JUMBO_LOSS;
		case 4:
			return CONCERT_LOSS;
		default:
			return 1.0;
		}
	}

	void ResonatorBank::setup(const BodyModuleParams &p, double f0, double sr, bool keepState)
	{
		if (!keepState)
			reset();

		const Topology *topology = TopologyRegistry::forGeometry(p.geom);
		if (topology == nullptr)
		{
			count = 0;
			return;
		}

		double effectiveScale = std::max(MIN_BODY_SCALE, p.body_size);
		double noteFreq = (f0 * std::pow(2.0, p.pitchOffset / SEMITONES_PER_OCTAVE)) / effectiveScale;

		ModeBuffer raw;
		mass = topology->computeModes(p, noteFreq, effectiveScale, raw);

		std::sort(raw.begin(), raw.end(), [](const RawMode &x, const RawMode &y)
				  { return x.f < y.f; });
		double dt = 1.0 / sr;

		int newCount = 0;
		for (const auto &r : raw)
		{
			if (newCount >= MODES_PER_MODULE || r.f >= MODE_NYQUIST_RATIO * sr)
				break;
			int k = newCount++;
			at_e[k] = r.at_e;
			at_p[k] = r.at_p;
			if (!keepState)
				at_p_cur[k] = r.at_p;

			double sigma = PI * r.f * p.loss * bodyLossMultiplier(p.body, k) + MODE_BASE_DAMPING;
			double w = 2.0 * PI * r.f;
			double wd = std::sqrt(std::max(w * w - sigma * sigma, MIN_DAMPED_OMEGA_SQUARED));
			double radius = std::exp(-sigma * dt);

			a1[k] = 2.0 * radius * std::cos(wd * dt);
			a2[k] = radius * radius;
			b[k] = (dt * dt) / mass;
		}
		count = newCount;
	}

	double ResonatorBank::tick(double inputForce, double dt)
	{
		if (count == 0)
			return 0.0;

		double v_p = 0.0;
		for (int k = 0; k < count; ++k)
		{
			double free = a1[k] * q[k] - a2[k] * q1[k];
			double q_next = free + b[k] * at_e[k] * inputForce;
			double v_k = (q_next - q[k]) / dt;
			q1[k] = q[k];
			q[k] = q_next;

			at_p_cur[k] += PICKUP_SMOOTHING * (at_p[k] - at_p_cur[k]);
			v_p += at_p_cur[k] * v_k;
		}

		return std::clamp(v_p, -RESONATOR_OUTPUT_LIMIT, RESONATOR_OUTPUT_LIMIT);
	}

	double ResonatorBank::getFundamentalVelocity(double dt) const
	{
		return (count > 0) ? ((q[0] - q1[0]) / dt) : 0.0;
	}
}
