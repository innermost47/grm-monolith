// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/AnsweringBodies.hpp"
#include "models/bodies/CouplingMatrix.hpp"

namespace instrument
{
	class ResonatorBank;

	// The springs from what one note plays to the instruments it does not play, which are there once for all the notes. Each spring
	// pushes both of its ends alike (see SympatheticCoupling).
	class AnsweringThreads
	{
	public:
		void reset();
		// Who is tied to whom, and how tight. They tighten and let go little by little. One that was `silenced`
		// in this note does not answer it.
		void configure(const CouplingMatrix &coupling, const ResonatorBank (&bodies)[NUM_MODULES], const bool (&played)[NUM_MODULES],
			const bool (&silenced)[NUM_MODULES], AnsweringBodies &others);
		// One sample. `holds`: how much of each body of the note is still there. Adds what they push it with to `forces`.
		void exchange(const ResonatorBank (&bodies)[NUM_MODULES], const double (&holds)[NUM_MODULES], AnsweringBodies &others, double (&forces)[NUM_MODULES]);

	private:
		bool tied = false, calls[NUM_MODULES]{}; // the instruments this note wakes: how tight they are tied is known once they are there
		double stiffness[NUM_MODULES][NUM_MODULES]{}, wanted[NUM_MODULES][NUM_MODULES]{};
	};
}
