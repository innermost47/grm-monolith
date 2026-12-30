// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/SnareWires.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>
#include "models/bodies/GradientForce.hpp"

namespace instrument
{
	namespace
	{
		// Hertz's exponent 3/2: the powers of the penetration need one square root.
		static_assert(SNARE_CONTACT_EXPONENT == 1.5, "the contact potential is written for Hertz's exponent 3/2");

		// Contact potential Phi(eta) = K eta^(5/2) / (5/2) and its derivatives, nothing off the head.
		double potential(double eta)
		{
			return eta > 0.0 ? SNARE_CONTACT_STIFFNESS / (SNARE_CONTACT_EXPONENT + 1.0) * eta * eta * std::sqrt(eta) : 0.0;
		}

		double contactForce(double eta)
		{
			return eta > 0.0 ? SNARE_CONTACT_STIFFNESS * eta * std::sqrt(eta) : 0.0;
		}

		double contactStiffness(double eta)
		{
			return eta > 0.0 ? SNARE_CONTACT_EXPONENT * SNARE_CONTACT_STIFFNESS * std::sqrt(eta) : 0.0;
		}

		// The discrete gradient (Phi(next) - Phi(previous)) / (next - previous) and its derivative in next: the
		// force that makes the work done over the two steps equal the change in contact energy.
		GradientForce discreteGradient(double next, double previous)
		{
			const double step = next - previous;
			if (std::abs(step) < SNARE_GRADIENT_MIN_STEP)
			{
				const double middle = 0.5 * (next + previous);
				return {contactForce(middle), 0.5 * contactStiffness(middle)};
			}
			const double force = (potential(next) - potential(previous)) / step;
			return {force, (contactForce(next) - force) / step};
		}
	}

	void SnareWires::configure(double strainerTarget, int strands, double rate)
	{
		targetStrainer = std::clamp(strainerTarget, 0.0, 1.0);
		if (targetStrainer > 0.0)
			engaged = true; // from off, the strainer lifts the strands from below the head
		strands = std::clamp(strands, 1, SNARE_STRANDS_MAX);
		if (strands == strandCount && rate == sampleRate)
			return;

		const int previousCount = strandCount;
		strandCount = strands;
		sampleRate = rate;
		const double dt = 1.0 / sampleRate;
		strainerStep = dt / SNARE_STRAINER_SECONDS;
		strandMass = SNARE_STRAND_DENSITY * PI * SNARE_STRAND_RADIUS * SNARE_STRAND_RADIUS * SNARE_STRAND_LENGTH / SNARE_CONTACT_POINTS;
		forceToStep = dt * dt / strandMass;
		applyStrainer(SNARE_REST_ITERATIONS);
		for (int j = previousCount; j < strandCount; ++j)
			u[j] = u1[j] = restPenetration[j] - preload; // a new strand lies at rest
	}

	// Penetration of a strand resting against a still head, where the string's load equals the contact force:
	// K eta^alpha = k (preload - eta). Newton (the left side is convex, so it converges from the preload).
	double SnareWires::refineRestPenetration(double start, double springStiffness, double preloadDistance, int iterations)
	{
		double eta = std::clamp(start, 0.0, preloadDistance);
		for (int iteration = 0; iteration < iterations && eta > 0.0; ++iteration)
		{
			const double residual = contactForce(eta) - springStiffness * (preloadDistance - eta);
			eta = std::clamp(eta - residual / (contactStiffness(eta) + springStiffness), 0.0, preloadDistance);
		}
		return eta;
	}

	// restIterations == SNARE_REST_ITERATIONS solves the rest state from the preload; fewer refine the last one.
	void SnareWires::applyStrainer(int restIterations)
	{
		const double dt = 1.0 / sampleRate;
		const double radius = std::exp(-SNARE_STRAND_DECAY * dt);
		const double tension = SNARE_STRAND_TENSION_MIN + strainer * (SNARE_STRAND_TENSION_MAX - SNARE_STRAND_TENSION_MIN);
		preload = strainer * SNARE_PRELOAD_MAX;
		std::fill(std::begin(staticForce), std::end(staticForce), 0.0);
		for (int j = 0; j < strandCount; ++j)
		{
			// strands of a set differ slightly in tension: their frequencies spread evenly
			const double spread = strandCount > 1 ? 2.0 * j / (strandCount - 1) - 1.0 : 0.0;
			const double stringStiffness = 4.0 * tension * (1.0 + SNARE_STRAND_TENSION_SPREAD * spread) / SNARE_STRAND_LENGTH;
			const double w = std::sqrt(stringStiffness / strandMass);
			a1[j] = 2.0 * radius * std::cos(std::sqrt(std::max(w * w - SNARE_STRAND_DECAY * SNARE_STRAND_DECAY, 0.0)) * dt);
			a2[j] = radius * radius;
			// the static stiffness the recursion itself has (u = a1 u - a2 u - forceToStep F), so a strand at
			// rest stays exactly at rest
			stiffness[j] = (1.0 - a1[j] + a2[j]) / forceToStep;
			const double start = restIterations >= SNARE_REST_ITERATIONS ? preload : restPenetration[j];
			restPenetration[j] = refineRestPenetration(start, stiffness[j], preload, restIterations);
			staticForce[pointOf(j)] += stiffness[j] * (preload - restPenetration[j]);
		}
	}

	void SnareWires::reset()
	{
		strainer = targetStrainer;
		engaged = strainer > 0.0;
		if (sampleRate > 0.0)
			applyStrainer(SNARE_REST_ITERATIONS);
		for (int j = 0; j < strandCount; ++j)
			u[j] = u1[j] = restPenetration[j] - preload; // pressed into the head by the strainer
		std::fill(std::begin(previousHead), std::end(previousHead), 0.0);
	}

	// The strainer moves the strings' rest point and tension, not the strands: they keep their place and feel
	// their strings tighten or ease.
	void SnareWires::moveStrainer()
	{
		if (strainer == targetStrainer)
			return;
		const double previousPreload = preload;
		strainer += std::clamp(targetStrainer - strainer, -strainerStep, strainerStep);
		applyStrainer(SNARE_REST_REFINE_ITERATIONS);
		const double shift = previousPreload - preload;
		for (int j = 0; j < strandCount; ++j)
		{
			u[j] += shift;
			u1[j] += shift;
		}
	}

	void SnareWires::solvePoints(double (&matrix)[SNARE_CONTACT_POINTS][SNARE_CONTACT_POINTS], double (&rhs)[SNARE_CONTACT_POINTS])
	{
		constexpr int n = SNARE_CONTACT_POINTS;
		for (int col = 0; col < n; ++col)
		{
			int pivot = col;
			for (int row = col + 1; row < n; ++row)
				if (std::abs(matrix[row][col]) > std::abs(matrix[pivot][col]))
					pivot = row;
			std::swap(matrix[col], matrix[pivot]);
			std::swap(rhs[col], rhs[pivot]);
			for (int row = col + 1; row < n; ++row)
			{
				const double factor = matrix[row][col] / matrix[col][col];
				for (int k = col; k < n; ++k)
					matrix[row][k] -= factor * matrix[col][k];
				rhs[row] -= factor * rhs[col];
			}
		}
		for (int row = n - 1; row >= 0; --row)
		{
			for (int k = row + 1; k < n; ++k)
				rhs[row] -= matrix[row][k] * rhs[k];
			rhs[row] /= matrix[row][row];
		}
	}

	// Unknowns: each strand's next penetration eta_j and each contact point's next displacement y_g, with F_j the
	// discrete gradient between eta_j and its value one sample ago, N_g the strands' net force at point g:
	//   strand j at point g: eta_j - (freeNext_j + preload - y_g) + forceToStep F_j = 0
	//   point g:             y_g - free_g - sum_h C_gh N_h - c_g A = 0
	// with the air A = k (body - y_d) at the drive point, y_d = free_d + C_dd A + sum_h c_h N_h. Eliminating A:
	//   A = k (body - free_d - sum_h c_h N_h) / (1 + k C_dd), so free_g and C_gh take a rank-one correction.
	// Newton then eliminates each strand's correction into the points' equations.
	void SnareWires::tick(const ContactPoints &head, double bodyDisplacement, double airStiffness,
						  double (&contactForces)[SNARE_CONTACT_POINTS], double &driveForce)
	{
		std::fill(std::begin(contactForces), std::end(contactForces), 0.0);
		driveForce = 0.0;
		if (head.count != SNARE_CONTACT_POINTS)
			return;
		if (engaged)
			moveStrainer();

		const double airShare = airStiffness / (1.0 + airStiffness * head.driveCompliance);
		double free[SNARE_CONTACT_POINTS], compliance[SNARE_CONTACT_POINTS][SNARE_CONTACT_POINTS];
		for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
		{
			free[g] = head.freeDisplacement[g] + head.driveContactCompliance[g] * airShare * (bodyDisplacement - head.driveFreeDisplacement);
			for (int h = 0; h < SNARE_CONTACT_POINTS; ++h)
				compliance[g][h] = head.compliance[g][h] - airShare * head.driveContactCompliance[g] * head.driveContactCompliance[h];
		}

		double netForce[SNARE_CONTACT_POINTS] = {};
		if (engaged)
		{
			double headNext[SNARE_CONTACT_POINTS];
			std::copy(std::begin(free), std::end(free), std::begin(headNext));
			for (int j = 0; j < strandCount; ++j)
			{
				const int g = pointOf(j);
				freeNext[j] = a1[j] * u[j] - a2[j] * u1[j];
				previousPenetration[j] = u1[j] + preload - previousHead[g];
				// warm start: the penetration keeps its last step
				penetration[j] = 2.0 * (u[j] + preload - head.displacement[g]) - previousPenetration[j];
			}

			for (int iteration = 0; iteration < SNARE_SOLVER_ITERATIONS; ++iteration)
			{
				double pointForce[SNARE_CONTACT_POINTS] = {}, pointResidualTerm[SNARE_CONTACT_POINTS] = {}, pointWeight[SNARE_CONTACT_POINTS] = {};
				double strandResidual[SNARE_STRANDS_MAX], strandPivot[SNARE_STRANDS_MAX];
				for (int j = 0; j < strandCount; ++j)
				{
					const int g = pointOf(j);
					const GradientForce gradient = discreteGradient(penetration[j], previousPenetration[j]);
					pointForce[g] += gradient.force;
					strandResidual[j] = penetration[j] - (freeNext[j] + preload - headNext[g]) + forceToStep * gradient.force;
					strandPivot[j] = 1.0 + forceToStep * gradient.slope;
					const double weight = gradient.slope / strandPivot[j];
					pointResidualTerm[g] += weight * strandResidual[j];
					pointWeight[g] += weight;
				}

				double matrix[SNARE_CONTACT_POINTS][SNARE_CONTACT_POINTS], step[SNARE_CONTACT_POINTS];
				for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
				{
					double residual = headNext[g] - free[g];
					double coupled = 0.0;
					for (int h = 0; h < SNARE_CONTACT_POINTS; ++h)
					{
						residual -= compliance[g][h] * (pointForce[h] - staticForce[h]);
						coupled += compliance[g][h] * pointResidualTerm[h];
						matrix[g][h] = (g == h ? 1.0 : 0.0) + compliance[g][h] * pointWeight[h];
					}
					step[g] = -(residual + coupled);
				}
				solvePoints(matrix, step);

				double largestStep = 0.0;
				for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
				{
					headNext[g] += step[g];
					largestStep = std::max(largestStep, std::abs(step[g]));
				}
				for (int j = 0; j < strandCount; ++j)
				{
					const double strandStep = -(strandResidual[j] + step[pointOf(j)]) / strandPivot[j];
					penetration[j] += strandStep;
					largestStep = std::max(largestStep, std::abs(strandStep));
				}
				if (largestStep < SNARE_SOLVER_TOLERANCE)
					break;
			}

			for (int j = 0; j < strandCount; ++j)
			{
				const double force = discreteGradient(penetration[j], previousPenetration[j]).force;
				u1[j] = u[j];
				u[j] = freeNext[j] - forceToStep * force;
				netForce[pointOf(j)] += force;
			}
			for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
				netForce[g] -= staticForce[g];
			if (strainer <= 0.0 && targetStrainer <= 0.0)
				engaged = false; // the strainer is released: the strands hang below the head
		}

		double contactsOnDrive = 0.0;
		for (int g = 0; g < SNARE_CONTACT_POINTS; ++g)
		{
			contactForces[g] = netForce[g];
			contactsOnDrive += head.driveContactCompliance[g] * netForce[g];
			previousHead[g] = head.displacement[g];
		}
		driveForce = airShare * (bodyDisplacement - head.driveFreeDisplacement - contactsOnDrive);
	}
}
