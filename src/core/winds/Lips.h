// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/midi/HandControls.hpp"

namespace instrument
{
	// What the wheels of a keyboard do to lips that blow: what a player does, and not what a synthesizer does to a note.
	class Lips
	{
	public:
		// The tongue goes from where the knobs hold it to the front and the top of the mouth, as from "o" to "i".
		static void shape(BodyModuleParams &params, const HandControls &hand);
		// How hard they are blown: that effort, 0 to 1, as the hand leaves it.
		static double effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity);
		// How much tighter they are held than the note asks for, as a ratio of frequencies. The tube keeps its length.
		static double tension(const BodyModuleParams &params, const HandControls &hand);
	};
}
