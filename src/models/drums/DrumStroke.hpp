// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/HandPart.hpp"

namespace instrument
{
	// One gesture of a hand on a drum: where it lands, how hard and long, and what stays on the head.
	struct DrumStroke
	{
		const char *name = "";
		double force = 1.0;		// against the module's Force (0: this drum does not play); of a hand, its speed
		double pos = 0.5;		// 0 centre .. 1 rim
		double hardness = 0.5;	// of the mallet, or how firm the hand is
		HandPart hand = HandNone;
		double finger = -1.0;	// where a finger of the same hand rests (below 0: none)
		double palm = 0.0;		// 1/s, damping of the whole head by a hand left on it
		double bend = 0.0;		// semitones the heel of the hand adds while pressing
		double bendSeconds = 0.1;
		const char *brief = ""; // its name in four letters, for a step
		double swing = 1.0;		// how much faster than its key asks it comes: the player's share of the force
		double gain = 1.0;		// how loud it is heard, the same stroke
		bool plays() const { return force > 0.0; }
		// What the hand did when it landed stays done, whatever is set since.
		void keepBlow(const DrumStroke &landed)
		{
			force = landed.force;
			hardness = landed.hardness;
			swing = landed.swing;
			gain = landed.gain;
		}
	};
}
