// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/feel/answer/StrokeSpot.hpp"

namespace instrument
{
	// Where a hand can land on a body as it is solved, and how long it rings there. Neither allocates nor waits: what the audio thread adds
	// must be the same in each rendering, so nothing here depends on another thread.
	class HeadSpots
	{
	public:
		static int of(const BodyModuleParams &body, StrokeSpot *found); // of a drum, at most DRUM_PADS; how many
		static double ring(const BodyModuleParams &body, double palm = 0.0); // seconds, to lose two thirds of its strength
	};
}
