// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/OpenString.hpp"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/strings/MeendLaw.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// Solves with the GRM how every stopped note of the sitar bends when pulled along its parda.
	class MeendSolver
	{
	public:
		// Fills map.meend for a keytracked sitar and clears it for any other body.
		// The left hand pressing a string beside its bridge, as on a guzheng.
		static MeendLaw pressed(const OpenString &wire, double tension);
		static void apply(const BodyModuleParams &params, NoteMap &map);
		// Lateral force (N) that plays the observed meend at the easiest parda of the main string.
		static double fingerForce();
		static double requiredForce(double availableTravel);
		static MeendTiming timing(double manualMs);
		// The unpulled law of `hz` stopped on this string, and its tension (N).
		static MeendLaw fretted(const OpenString &wire, double hz, double &tension);
	};
}
