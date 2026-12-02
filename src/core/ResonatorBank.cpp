// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ResonatorBank.h"
#include <algorithm>
#include <cmath>
#include "core/topologies/TopologyRegistry.h"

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

	// Splits each mode into two halves detuned by +/- cents/2: the beating of degenerate modes in real drums,
	// bells and plates, or of the unison strings of a piano course.
	void ResonatorBank::addDoublets(const ModeBuffer &in, double cents, ModeBuffer &out)
	{
		const double up = std::pow(2.0, 0.5 * cents / CENTS_PER_OCTAVE);
		for (const auto &m : in)
		{
			out.push({m.f / up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay});
			out.push({m.f * up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay});
		}
	}

	void ResonatorBank::setup(const BodyModuleParams &p, double noteF0, double sr, bool keepState)
	{
		if (!keepState)
			reset();

		const Topology *topology = TopologyRegistry::forGeometry(p.geom);
		if (topology == nullptr)
		{
			count = 0;
			return;
		}

		const double baseF0 = (p.keytrack && topology->followsNote()) ? noteF0 : topology->fundamental(p);
		const double f0 = baseF0 * std::pow(2.0, p.pitchOffset / SEMITONES_PER_OCTAVE);

		const int previousCount = count;
		const double previousGain = outputGain;
		double previousOmega[MODES_PER_MODULE];
		std::copy(std::begin(omega), std::end(omega), std::begin(previousOmega));

		ModeBuffer raw;
		mass = topology->computeModes(p, f0, raw);
		outputGain = std::clamp(mass / OUTPUT_REFERENCE_MASS, OUTPUT_GAIN_MIN, OUTPUT_GAIN_MAX);

		auto byFrequency = [](const RawMode &x, const RawMode &y)
		{ return x.f < y.f; };
		std::sort(raw.begin(), raw.end(), byFrequency);

		// Doublets are built from the lowest modes first, so the bank keeps the lowest pairs.
		ModeBuffer doubled;
		if (p.detune > 0.0)
		{
			addDoublets(raw, p.detune, doubled);
			std::sort(doubled.begin(), doubled.end(), byFrequency);
		}
		const ModeBuffer &sorted = p.detune > 0.0 ? doubled : raw;

		const double dt = 1.0 / sr;
		const double lowest = sorted.count > 0 ? sorted.items[0].f : 1.0;
		lowestFrequency = lowest;

		int newCount = 0;
		for (const auto &r : sorted)
		{
			if (newCount >= MODES_PER_MODULE || r.f >= MODE_NYQUIST_RATIO * sr)
				break;
			if (!(r.f > 0.0))
				continue;
			const int k = newCount++;
			at_e[k] = r.at_e;
			at_p[k] = r.at_p;
			if (!keepState)
				at_p_cur[k] = r.at_p;

			// Loss: 1/Q of the lowest mode, scaled by (f / f_lowest)^tilt, plus supports and the topology's own losses.
			const double sigma = PI * r.f * p.loss * std::pow(r.f / lowest, p.tilt) + MODE_BASE_DAMPING + r.extraDecay;
			if (k == 0)
				lowestDamping = sigma;
			const double w = 2.0 * PI * r.f;
			omega[k] = w;
			const double wd = std::sqrt(std::max(w * w - sigma * sigma, MIN_DAMPED_OMEGA_SQUARED));
			const double radius = std::exp(-sigma * dt);

			a1[k] = 2.0 * radius * std::cos(wd * dt);
			a2[k] = radius * radius;
			b[k] = (dt * dt) / mass;
		}
		for (int k = newCount; k < count; ++k)
			q[k] = q1[k] = 0.0;
		count = newCount;
		computeResidual(sr);
		if (!keepState)
			residualInput = residualOutput = 0.0;
		if (keepState)
			keepOutputContinuous(previousCount, previousOmega, previousGain);
	}

	void ResonatorBank::computeResidual(double sampleRate)
	{
		const int span = std::min(RESIDUAL_DENSITY_MODES, count);
		if (span < 2)
		{
			residualAdmittance = 0.0;
			return;
		}
		const double topHz = omega[count - 1] / (2.0 * PI);
		const double bandHz = (omega[count - 1] - omega[count - span]) / (2.0 * PI);
		double shape = 0.0;
		for (int k = count - span; k < count; ++k)
			shape += at_e[k] * at_e[k];
		shape /= span;
		const double density = bandHz > 0.0 ? (span - 1) / bandHz : 0.0;
		residualAdmittance = density * shape / (4.0 * mass);
		residualPole = std::exp(-2.0 * PI * topHz / sampleRate);
	}

	// A body changed while it rings (material, size, tension, an LFO...): each mode keeps the velocity it gives
	// the output, so the sound changes colour without a jump; the new body's own level comes with the next strike.
	// Velocity amplitude is omega x displacement amplitude, the output is outputGain x velocity.
	void ResonatorBank::keepOutputContinuous(int previousCount, const double (&previousOmega)[MODES_PER_MODULE], double previousGain)
	{
		const int kept = std::min(previousCount, count);
		for (int k = 0; k < kept; ++k)
		{
			const double scale = (previousOmega[k] * previousGain) / (omega[k] * outputGain);
			if (!std::isfinite(scale))
				continue;
			q[k] *= scale;
			q1[k] *= scale;
		}
	}

	double ResonatorBank::couplingDisplacement() const
	{
		double y = 0.0;
		for (int k = 0; k < count; ++k)
			y += at_p_cur[k] * q[k];
		return y;
	}

	// q_next = a1 q - a2 q1 + b at_e F: the free part gives the free velocity, b at_e^2 / dt the admittance.
	DrivePoint ResonatorBank::drivePoint(double dt) const
	{
		DrivePoint point;
		for (int k = 0; k < count; ++k)
		{
			point.freeVelocity += at_e[k] * (freeDisplacement(k) - q[k]);
			point.admittance += at_e[k] * at_e[k] * b[k];
		}
		point.freeVelocity /= dt;
		point.admittance /= dt;
		return point;
	}

	double ResonatorBank::fundamentalStiffness() const
	{
		if (count == 0)
			return 0.0;
		const double w = 2.0 * PI * lowestFrequency;
		return mass * w * w;
	}

	double ResonatorBank::tick(double exciterForce, double couplingForce, double dt)
	{
		if (count == 0)
			return 0.0;

		double v_p = 0.0;
		for (int k = 0; k < count; ++k)
		{
			double q_next = freeDisplacement(k) + b[k] * (at_e[k] * exciterForce + at_p_cur[k] * couplingForce);
			double v_k = (q_next - q[k]) / dt;
			q1[k] = q[k];
			q[k] = q_next;

			at_p_cur[k] += PICKUP_SMOOTHING * (at_p[k] - at_p_cur[k]);
			v_p += at_p_cur[k] * v_k;
		}

		// The force, above the bank's top mode, through the residual admittance.
		residualOutput = residualPole * (residualOutput + exciterForce - residualInput);
		residualInput = exciterForce;
		v_p += residualOutput * residualAdmittance;

		return std::clamp(v_p * outputGain, -RESONATOR_SAFETY_LIMIT, RESONATOR_SAFETY_LIMIT);
	}

	// Next displacement of mode k without new force: a damped radius r becomes r * damperRadius.
	double ResonatorBank::freeDisplacement(int k) const
	{
		return damperRadius * (a1[k] * q[k] - damperRadius * a2[k] * q1[k]);
	}

	void ResonatorBank::setExtraDamping(double decayPerSecond, double dt)
	{
		damperRadius = std::exp(-decayPerSecond * dt);
	}
}
