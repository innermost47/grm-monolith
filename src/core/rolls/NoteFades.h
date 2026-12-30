// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/ResonatorBank.h"
#include "models/modules/Model.hpp"
#include "models/bodies/SolvedBodies.hpp"

namespace instrument
{
	// How fast each note of a struck or plucked body dies away, read in the very bank that will play it: what the window shows
	// of a note is what it does. Solver thread; `bodies` takes the bodies of the model too.
	class NoteFades
	{
	public:
		void solve(const Model &model, double sampleRate, SolvedBodies &bodies);

	private:
		ResonatorBank bank;
	};
}
