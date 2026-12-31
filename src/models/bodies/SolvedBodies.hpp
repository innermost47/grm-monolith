// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/rolls/NoteFade.hpp"

namespace instrument
{
	// The four bodies as the network last solved them, for the window that draws their modes.
	struct SolvedBodies
	{
		BodyModuleParams modules[NUM_MODULES];
		unsigned rank = 0; // another one each time they are solved again
		std::array<std::array<NoteFade, MIDI_KEY_COUNT>, NUM_MODULES> fades{}; // of each key
	};
}
