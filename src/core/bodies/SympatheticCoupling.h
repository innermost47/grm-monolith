// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/ResonatorBank.h"
#include "models/bodies/CouplingMatrix.hpp"

namespace instrument
{
	// Bidirectional sympathetic coupling: every pair of bodies is joined by a bridge spring between their
	// coupling points. The spring pushes both bodies with equal and opposite forces (energy goes both ways and
	// is conserved by the spring itself), so energy flows where the modes of the bodies coincide.
	// Stiffness = strength x impedance transmission (GRM) x a fraction of the softer body's fundamental
	// stiffness, which keeps the explicit scheme stable for every pair of bodies.
	class SympatheticCoupling
	{
	public:
		// To call after any body was set up again (note, live parameter change, LFO). `struck`: at once; otherwise the springs tighten
		// or let go little by little. `there`: one bit for each body that is in this voice, the others hold nothing.
		void configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES], bool struck = true, unsigned there = ~0u);

		// Coupling force on every body from the bodies' current displacements. `holds`: how much of each one is still there, 0 to 1. A
		// spring lets go with the body that fades, never at once.
		void computeForces(const ResonatorBank (&bodies)[NUM_MODULES], const double (&holds)[NUM_MODULES], double (&forces)[NUM_MODULES]);

		// Whether a spring joins this body to another one: it can be set ringing without being played.
		bool reaches(int body) const { return joined[body]; }

	private:
		void link(); // who is joined to whom
		void slide();

		bool connected = false, sliding = false;
		bool joined[NUM_MODULES] = {};
		double stiffness[NUM_MODULES][NUM_MODULES] = {}, wanted[NUM_MODULES][NUM_MODULES] = {};
	};
}
