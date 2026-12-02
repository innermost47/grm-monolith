// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SnareWires.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		double contactForce(double penetration, double maxStiffness)
		{
			if (penetration <= 0.0)
				return 0.0;
			const double hertz = SNARE_CONTACT_STIFFNESS * std::pow(penetration, SNARE_CONTACT_EXPONENT);
			return std::min(hertz, maxStiffness * penetration);
		}
	}

	void SnareWires::configure(double engagement, double sampleRate)
	{
		const bool wasEngaged = engaged;
		engaged = engagement > 0.0;
		if (!engaged || (wasEngaged && engagement == configuredEngagement && sampleRate == configuredRate))
			return;
		configuredEngagement = engagement;
		configuredRate = sampleRate;

		const double dt = 1.0 / sampleRate;
		const double newPreload = std::clamp(engagement, 0.0, 1.0) * SNARE_PRELOAD_MAX;
		maxContactStiffness = wireMass * std::pow(SNARE_CONTACT_STABILITY / dt, 2.0);
		const double radius = std::exp(-SNARE_WIRE_DECAY * dt);

		// Strands differ slightly (length, coil, how the strainer holds them): their frequencies spread evenly.
		for (int j = 0; j < SNARE_WIRE_COUNT; ++j)
		{
			const double spread = SNARE_WIRE_COUNT > 1 ? static_cast<double>(j) / (SNARE_WIRE_COUNT - 1) : 0.0;
			const double w = 2.0 * PI * (SNARE_WIRE_FREQUENCY_MIN + spread * (SNARE_WIRE_FREQUENCY_MAX - SNARE_WIRE_FREQUENCY_MIN));
			stiffness[j] = wireMass * w * w;
			a1[j] = 2.0 * radius * std::cos(std::sqrt(std::max(w * w - SNARE_WIRE_DECAY * SNARE_WIRE_DECAY, 0.0)) * dt);
			a2[j] = radius * radius;
		}
		preload = newPreload;
		staticForce = 0.0;
		for (int j = 0; j < SNARE_WIRE_COUNT; ++j)
		{
			restPenetration[j] = solveRestPenetration(stiffness[j], preload);
			staticForce += stiffness[j] * (preload - restPenetration[j]);
		}
		if (!wasEngaged)
			reset(); // a strainer turning on lays the strands at rest; a tension change lets them move
	}

	// Penetration of a strand resting against a still head, where its spring's load equals the contact force:
	// K eta^alpha = k (preload - eta). Newton from the preload itself (the left side is convex, so it converges).
	double SnareWires::solveRestPenetration(double springStiffness, double preloadDistance)
	{
		double eta = preloadDistance;
		for (int iteration = 0; iteration < SNARE_REST_ITERATIONS; ++iteration)
		{
			const double hertz = SNARE_CONTACT_STIFFNESS * std::pow(eta, SNARE_CONTACT_EXPONENT);
			const double residual = hertz - springStiffness * (preloadDistance - eta);
			const double slope = SNARE_CONTACT_EXPONENT * hertz / eta + springStiffness;
			eta = std::clamp(eta - residual / slope, 0.0, preloadDistance);
			if (eta <= 0.0)
				break;
		}
		return eta;
	}

	void SnareWires::reset()
	{
		for (int j = 0; j < SNARE_WIRE_COUNT; ++j)
			u[j] = u1[j] = restPenetration[j] - preload; // pressed into the head by its spring
		relativeVelocity = 0.0;
		previousHead = 0.0;
	}

	double SnareWires::tick(double headDisplacement, double dt)
	{
		if (!engaged)
			return 0.0;

		const double b = dt * dt / wireMass;
		const double headVelocity = (headDisplacement - previousHead) / dt;
		previousHead = headDisplacement;
		double onHead = 0.0;
		double slipSum = 0.0;
		for (int j = 0; j < SNARE_WIRE_COUNT; ++j)
		{
			const double penetration = (u[j] + preload) - headDisplacement;
			const double force = contactForce(penetration, maxContactStiffness);
			const double next = a1[j] * u[j] - a2[j] * u1[j] - b * force;
			slipSum += (next - u[j]) / dt - headVelocity;
			u1[j] = u[j];
			u[j] = next;
			onHead += force;
		}
		// The strands soon rattle independently (their motion turns chaotic within milliseconds, Torin, Hamilton &
		// Bilbao, DAFx 2014): their powers add, so the set sounds sqrt(N) times one strand.
		relativeVelocity = slipSum / std::sqrt(static_cast<double>(SNARE_WIRE_COUNT));
		return onHead - staticForce;
	}
}
