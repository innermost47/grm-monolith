// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/ContactPoints.hpp"

namespace instrument
{
	// The strands of a snare set on the snare-side head, and the shell's air that pushes that head.
	// Each strand is a steel string across the head, held by the strainer: the part of it that follows its contact
	// point is a mass on the string's restoring stiffness, pressed into the head by the strainer, in one-sided
	// power-law contact with it. The head throws it off when it moves away faster than the string can follow, and
	// it slams back, again and again: the rattle. Strands touch the head at SNARE_CONTACT_POINTS points along their
	// length, each where the head moves its own way: their impacts soon drift apart and the rattle turns to noise.
	// The contacts and the air spring are solved together with the head's motion, implicitly, with the
	// energy-conserving discrete gradient of the contact potential (Bilbao, Torin & Chatziioannou, Acta Acustica
	// 101(1), 2015): stable whatever the head and the contact. Newton's method eliminates each strand into a
	// system the size of the contact points; the air spring, linear, folds into that system exactly.
	class SnareWires
	{
	public:
		// strainer: 0 (off) to 1 (tight: strands tensioned and pressed hard, crisp and short). The strainer follows
		// it at the lever's speed; a change of strands lays the new ones at rest.
		void configure(double strainer, int strands, double sampleRate);
		// Strands at rest against a still head at the strainer's tension (after the head itself was reset).
		void reset();

		// True while the strands press on the head (also while the strainer is being released).
		bool isEngaged() const { return engaged; }

		// Forces of the coming sample on the head as felt at its contact and drive points: the strands' force at
		// each contact point (N, the strainer's static load excepted) and the air's at the drive point (N), the air
		// being a spring of airStiffness (N/m) between the body's next displacement (m) and the drive point.
		// Applied to the head this sample, they move it exactly where they were solved.
		void tick(const ContactPoints &head, double bodyDisplacement, double airStiffness,
				  double (&contactForces)[SNARE_CONTACT_POINTS], double &driveForce);

	private:
		static int pointOf(int strand) { return strand % SNARE_CONTACT_POINTS; }
		static double refineRestPenetration(double start, double springStiffness, double preloadDistance, int iterations);
		// Strand coefficients, preload and rest state at the strainer's current position.
		void applyStrainer(int restIterations);
		void moveStrainer();
		// (I + C diag(weights)) step = rhs, solved in place (Gaussian elimination with partial pivoting).
		static void solvePoints(double (&matrix)[SNARE_CONTACT_POINTS][SNARE_CONTACT_POINTS], double (&rhs)[SNARE_CONTACT_POINTS]);

		bool engaged = false;
		int strandCount = 0;
		double sampleRate = 0.0;
		double targetStrainer = 0.0, strainer = 0.0; // 0..1, knob and lever
		double strainerStep = 0.0;					 // per sample at the lever's speed
		double preload = 0.0;						 // m: rest position of the strands above the head's surface
		double strandMass = 0.0;					 // kg: the part of a strand following its contact point
		double forceToStep = 0.0;					 // dt^2 / strand mass: a strand's displacement per newton within one sample
		double staticForce[SNARE_CONTACT_POINTS] = {}; // N: strainer load at each point, balanced by the head's rest
		double a1[SNARE_STRANDS_MAX] = {}, a2[SNARE_STRANDS_MAX] = {}, stiffness[SNARE_STRANDS_MAX] = {};
		double restPenetration[SNARE_STRANDS_MAX] = {}; // m, strand pressed into a still head
		double u[SNARE_STRANDS_MAX] = {}, u1[SNARE_STRANDS_MAX] = {}; // displacement from the string's rest point
		double previousHead[SNARE_CONTACT_POINTS] = {};				// m, head at each point one sample ago
		// per-sample scratch of the solve
		double freeNext[SNARE_STRANDS_MAX] = {}, previousPenetration[SNARE_STRANDS_MAX] = {};
		double penetration[SNARE_STRANDS_MAX] = {};
	};
}
