// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ResonatorBank.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/NoteScaling.h"
#include "core/topologies/TopologyRegistry.h"

namespace instrument
{
	void ResonatorBank::reset()
	{
		count = 0;
		contactCount = 0;
		for (auto &r : contactResidual)
			r = ContactResidual{};
		for (int k = 0; k < MODES_PER_MODULE; ++k)
		{
			q[k] = q1[k] = 0.0;
			a1[k] = a2[k] = b[k] = 0.0;
			at_e[k] = at_p[k] = at_p_cur[k] = at_v[k] = 0.0;
		}
	}

	// Splits each mode into two halves detuned by +/- cents/2: the beating of degenerate modes in real drums,
	// bells and plates, or of the unison strings of a piano course.
	void ResonatorBank::addDoublets(const ModeBuffer &in, double cents, ModeBuffer &out)
	{
		const double up = std::pow(2.0, 0.5 * cents / CENTS_PER_OCTAVE);
		for (const auto &m : in)
		{
			out.push({m.f / up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay, m.at_v / SQRT2});
			out.push({m.f * up, m.at_e / SQRT2, m.at_p / SQRT2, m.extraDecay, m.at_v / SQRT2});
		}
	}

	double ResonatorBank::collectModes(const Topology &topology, const BodyModuleParams &params, double f0, ModeBuffer &sorted)
	{
		auto byFrequency = [](const RawMode &x, const RawMode &y)
		{ return x.f < y.f; };
		if (params.detune <= 0.0 || !topology.hasDoublets())
		{
			const double mass = topology.computeModes(params, f0, sorted);
			std::stable_sort(sorted.begin(), sorted.end(), byFrequency);
			return mass;
		}
		// Doublets are built from the lowest modes first, so the bank keeps the lowest pairs.
		ModeBuffer raw;
		const double mass = topology.computeModes(params, f0, raw);
		std::stable_sort(raw.begin(), raw.end(), byFrequency);
		addDoublets(raw, params.detune, sorted);
		std::stable_sort(sorted.begin(), sorted.end(), byFrequency);
		return mass;
	}

	// The shapes along the pickup line, one point per segment of the snare set: the same modes listened to
	// elsewhere, so the same order, frequencies and kept indices.
	void ResonatorBank::computeContactShapes(const Topology &topology, const BodyModuleParams &params, double f0,
											 const int (&kept)[MODES_PER_MODULE])
	{
		BodyModuleParams atPoint = params;
		for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
		{
			atPoint.pickup = (g + 0.5) / SNARE_CONTACT_POINTS;
			ModeBuffer sorted;
			collectModes(topology, atPoint, f0, sorted);
			for (int k = 0; k < count; ++k)
				at_c[g][k] = sorted.items[kept[k]].at_p;
		}
		contactCount = SNARE_CONTACT_POINTS;
	}

	void ResonatorBank::setup(const BodyModuleParams &knobs, double noteF0, double sr, bool keepState, const NoteMap *noteMap)
	{
		if (!keepState)
			reset();

		const Topology *topology = TopologyRegistry::forGeometry(knobs.geom);
		if (topology == nullptr)
		{
			count = 0;
			return;
		}

		const bool keytracked = knobs.keytrack && topology->followsNote();
		const double baseF0 = keytracked ? noteF0 : topology->fundamental(knobs);
		const double f0 = baseF0 * std::pow(2.0, knobs.pitchOffset / SEMITONES_PER_OCTAVE);
		// The solver scales dimensions by the interval from the body's own pitch. A geometry LFO
		// moves that origin, so read the equivalent interval without changing the played frequency.
		BodyModuleParams p = knobs;
		if (keytracked && noteMap != nullptr && noteMap->active)
		{
			const double ownF0 = topology->fundamental(knobs);
			const double ratio = ownF0 > 0.0 && noteMap->referenceF0 > 0.0 ? noteMap->referenceF0 / ownF0 : 1.0;
			p = NoteScaling::apply(knobs, *noteMap, f0 * ratio);
		}

		const int previousCount = count;
		const double previousGain = outputGain;
		double previousOmega[MODES_PER_MODULE];
		std::copy(std::begin(omega), std::end(omega), std::begin(previousOmega));

		ModeBuffer sorted;
		mass = collectModes(*topology, p, f0, sorted);
		surfaceArea = topology->surfaceArea(p, f0);
		outputGain = std::clamp(mass / OUTPUT_REFERENCE_MASS, OUTPUT_GAIN_MIN, OUTPUT_GAIN_MAX);

		const double dt = 1.0 / sr;
		const double lowest = sorted.count > 0 ? sorted.items[0].f : 1.0;
		lowestFrequency = lowest;

		int newCount = 0;
		int kept[MODES_PER_MODULE] = {}; // index in sorted of each mode the bank keeps
		for (int index = 0; index < sorted.count; ++index)
		{
			const RawMode &r = sorted.items[index];
			if (newCount >= MODES_PER_MODULE || r.f >= MODE_NYQUIST_RATIO * sr)
				break;
			if (!(r.f > 0.0))
				continue;
			const int k = newCount++;
			kept[k] = index;
			at_e[k] = pressureDriven ? r.at_v : r.at_e;
			at_v[k] = r.at_v;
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
		if (contactPointsEnabled)
			computeContactShapes(*topology, p, f0, kept);
		else
			contactCount = 0;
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
			residualAdmittance = contactResidualAdmittance = 0.0;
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

		// at the contact points, the same density through their own shapes
		double contactShape = 0.0;
		for (int g = 0; g < contactCount; ++g)
			for (int k = count - span; k < count; ++k)
				contactShape += at_c[g][k] * at_c[g][k];
		contactResidualAdmittance = contactCount > 0 ? density * contactShape / (span * contactCount * 4.0 * mass) : 0.0;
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

	double ResonatorBank::volumeDisplacement() const
	{
		double y = 0.0;
		for (int k = 0; k < count; ++k)
			y += at_v[k] * q[k];
		return surfaceArea * y;
	}

	double ResonatorBank::lipResonance(bool overblow, double fallback) const
	{
		if (!count)
			return fallback;
		if (overblow)
			for (int k = 1; k < count; ++k)
				if (omega[k] > omega[0] * LIPS_MIN_MODE_RATIO)
					return omega[k] / (2.0 * PI);
		return omega[0] / (2.0 * PI);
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

	// Same step as tick (q_next = free + b (at_e Fe + at_p Fc + sum at_c Fg)), read at the contact points and at
	// the drive point, Fe and Fg left to solve.
	ContactPoints ResonatorBank::contactPoints(double couplingForce, double dt) const
	{
		ContactPoints points;
		points.count = contactCount;
		// Each point also yields through the modes above the bank, a resistance (residual admittance) the
		// high-passed force drives: it bounds how hard a contact can hit the head.
		const double residualStep = dt * contactResidualAdmittance;
		for (int g = 0; g < contactCount; ++g)
		{
			points.displacement[g] = contactResidual[g].displacement;
			points.freeDisplacement[g] = contactResidual[g].displacement + residualStep * residualPole * (contactResidual[g].output - contactResidual[g].input);
			points.compliance[g][g] = residualStep * residualPole;
		}
		for (int k = 0; k < count; ++k)
		{
			const double next = freeDisplacement(k) + b[k] * at_p_cur[k] * couplingForce;
			points.driveFreeDisplacement += at_e[k] * next;
			points.driveCompliance += at_e[k] * at_e[k] * b[k];
			for (int g = 0; g < contactCount; ++g)
			{
				points.driveContactCompliance[g] += at_e[k] * at_c[g][k] * b[k];
				points.displacement[g] += at_c[g][k] * q[k];
				points.freeDisplacement[g] += at_c[g][k] * next;
				for (int h = 0; h <= g; ++h)
					points.compliance[g][h] += at_c[g][k] * at_c[h][k] * b[k];
			}
		}
		for (int g = 0; g < contactCount; ++g)
			for (int h = 0; h < g; ++h)
				points.compliance[h][g] = points.compliance[g][h];
		return points;
	}

	double ResonatorBank::fundamentalStiffness() const
	{
		if (count == 0)
			return 0.0;
		const double w = 2.0 * PI * lowestFrequency;
		return mass * w * w;
	}

	double ResonatorBank::tick(double exciterForce, double couplingForce, double dt, const double *contactForces)
	{
		if (count == 0)
			return 0.0;

		const int contacts = contactForces != nullptr ? contactCount : 0;

		double v_p = 0.0;
		for (int k = 0; k < count; ++k)
		{
			double drive = at_e[k] * exciterForce + at_p_cur[k] * couplingForce;
			for (int g = 0; g < contacts; ++g)
				drive += at_c[g][k] * contactForces[g];
			double q_next = freeDisplacement(k) + b[k] * drive;
			double v_k = (q_next - q[k]) / dt;
			q1[k] = q[k];
			q[k] = q_next;

			at_p_cur[k] += PICKUP_SMOOTHING * (at_p[k] - at_p_cur[k]);
			v_p += at_p_cur[k] * v_k;
		}

		// The forces, above the bank's top mode, through the residual admittance.
		const double drive = exciterForce + couplingForce;
		residualOutput = residualPole * (residualOutput + drive - residualInput);
		residualInput = drive;
		v_p += residualOutput * residualAdmittance;
		// each contact point through its own (the high modes under distant points ring independently)
		for (int g = 0; g < contacts; ++g)
		{
			auto &r = contactResidual[g];
			r.output = residualPole * (r.output + contactForces[g] - r.input);
			r.input = contactForces[g];
			r.displacement += dt * contactResidualAdmittance * r.output;
			v_p += r.output * contactResidualAdmittance;
		}

		return v_p * outputGain;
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
