// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/BodyScale.hpp"

namespace instrument
{
	// The body a keytracked module plays on every semitone from NOTE_MAP_LOWEST_NOTE, solved by the GRM network
	// (NoteMapSolver) and read on the audio thread (NoteScaling). Inactive: the module plays its knobs as they are.
	struct NoteMap
	{
		BodyScale notes[NOTE_MAP_SIZE];
		double referenceF0 = 0.0; // Fundamental of the unmodulated body used by the solver.
		bool active = false;
	};
}
