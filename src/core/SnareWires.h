// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Snare wires under a head: strands held by the strainer's springs against it, in one-sided power-law contact.
	// The head throws them off when it moves away faster than their springs can follow and they slam back, again
	// and again: the rattle. Forces act both ways; the strainer's static load is balanced by the head's rest
	// position, so engaging the wires never thumps.
	class SnareWires
	{
	public:
		// engagement: strainer tension, 0 (snares off) to 1 (tight: crisp and short); loose wires buzz longer.
		void configure(double engagement, double sampleRate);
		// Wires at rest against the head (after the head itself was reset).
		void reset();

		bool isEngaged() const { return engaged; }

		// One sample against the head's displacement at the wires (m): returns the force on the head (N).
		double tick(double headDisplacement, double dt);
		// Velocity of the strands relative to the head for the last sample (m/s): nothing while they lie on
		// it, the rattle while they fly off and slam back.
		double rattleVelocity() const { return relativeVelocity; }

	private:
		static double solveRestPenetration(double springStiffness, double preloadDistance);

		bool engaged = false;
		double configuredEngagement = -1.0, configuredRate = 0.0;
		double preload = 0.0;	 // m: rest position of the strands above the head's surface
		double wireMass = SNARE_SET_MASS / SNARE_WIRE_COUNT;
		double maxContactStiffness = 0.0;
		double staticForce = 0.0; // N: total strainer load, balanced by the head's rest position
		double a1[SNARE_WIRE_COUNT] = {}, a2[SNARE_WIRE_COUNT] = {}, stiffness[SNARE_WIRE_COUNT] = {};
		double restPenetration[SNARE_WIRE_COUNT] = {}; // m, strand pressed into a still head
		double u[SNARE_WIRE_COUNT] = {}, u1[SNARE_WIRE_COUNT] = {}; // displacement from the spring's rest point
		double relativeVelocity = 0.0;
		double previousHead = 0.0;
	};
}
