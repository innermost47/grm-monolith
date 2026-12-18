// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/ResonatorBank.h"
#include "models/CouplingMatrix.hpp"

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
		// To call after any body was set up again (note, live parameter change, LFO).
		void configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES]);

		// Coupling force on every body from the bodies' current displacements.
		void computeForces(const ResonatorBank (&bodies)[NUM_MODULES], double (&forces)[NUM_MODULES]) const;

	private:
		bool connected = false;
		double stiffness[NUM_MODULES][NUM_MODULES] = {};
	};
}
