// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/StringSet.hpp"
#include "models/JawariProfile.hpp"
#include <optional>
#include "models/MeendLaw.hpp"
#include "models/TarabPlan.hpp"
#include "core/CoreConstants.hpp"
#include "models/BodyScale.hpp"
#include "models/PianoString.hpp"
#include "models/Soundboard.hpp"

namespace instrument
{
	// The body a keytracked module plays on every semitone from NOTE_MAP_LOWEST_NOTE, solved by the GRM network
	// (NoteMapSolver) and read on the audio thread (NoteScaling). Inactive: the module plays its knobs as they are.
	struct NoteMap
	{
		BodyScale notes[NOTE_MAP_SIZE];
		MeendLaw meend[NOTE_MAP_SIZE]; // sitar only: the pull of each stopped note
		StringSet stringSet = GenericStrings;
		const PianoString *pianoKeys = nullptr; // shared immutable scale, owned by PianoScaleSolver
		const Soundboard *soundboard = nullptr;
		std::optional<JawariProfile> jawari;
		TarabPlan tarab;
		const double *damperWeights = nullptr;
		double lidCoefficient = 0.0, lidDepth = 0.0;
		double referenceF0 = 0.0; // Fundamental of the unmodulated body used by the solver.
		bool active = false;
	};
}
