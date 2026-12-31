// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/MouthOrder.hpp"

namespace instrument
{
	// Where the organs of the mouth that sounds in a module stand, as the last block left them.
	struct MouthReading
	{
		MouthGesture gesture;
		bool sounds = false; // otherwise nobody sings, and the mouth is where the knobs put it
		std::array<MouthStroke, SHUTTERS> strokes{}; // of the consonant it makes
	};
}
