// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The instruments nobody plays, one body each, as every note that sounds feels them through their threads. In one sample: how
	// they move, then what the notes push them with.
	struct AnsweringBodies
	{
		double moves[NUM_MODULES]{};	 // m, where a thread is tied
		double gone[NUM_MODULES]{};		 // 0 to 1: a thread lets go with the body that fades, and holds the next one little by little
		double stiffness[NUM_MODULES]{}; // N/m, of the fundamental
		double push[NUM_MODULES]{};		 // N
		double response[NUM_MODULES]{}; // previous uncompressed answer, relative to full scale
		double held[NUM_MODULES]{}, holding[NUM_MODULES]{}; // N/m, by all the threads together: over the last sample, and so far in this one
		bool called[NUM_MODULES]{};		 // a note is tied to it

		// Once they have moved, for the notes of the next sample.
		void turn()
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				held[i] = holding[i];
				push[i] = holding[i] = 0.0;
				called[i] = false;
			}
		}
	};
}
