// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	// The body that plays one note, relative to the knobs: natural logarithms of the factors applied to the size,
	// thickness and tension (0: the knob value). Kept as logarithms so notes in between interpolate geometrically.
	struct BodyScale
	{
		double logSize = 0.0;
		double logThickness = 0.0;
		double logTension = 0.0;
		double bending = 1.0; // stiffness of a wound string against a plain one of the same mass
		double open = 0.0;	  // Hz, of the string a finger stops to play it; 0 when the string sounds whole
		WireLoss loss;		  // of the measured wire, unknown for a wound or a nylon string
		int string = -1;	  // the one of its set that plays it, from the bass; -1 without a set
		double pull = 0.0;	  // semitones, how far a reed drags the note from the resonance of its pipe (ReedTuner)
		double freer[2] = {};  // and with the lips halfway to, then at the most room the wheel gives it
	};
}
