// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/VoiceFlesh.hpp"

namespace instrument
{
	// What the muscles of a throat are asked for: where they go, never at once.
	struct ThroatHold
	{
		double hz = 0.0;		  // the note
		double gap = 0.0;		  // m, half of what is left behind the folds
		double leak = 0.0;		  // m^2, the slit between the cartilages
		double size = 1.0;		  // of the folds, over what the person was born with
		double unlike = 0.0;	  // how much tighter one fold is than the note asks, and the other slacker
		double squeeze = 0.0;	  // how fast the ventricular folds beat against the note, 0 when they stand apart
		double squeezed = 0.0;	  // m, half of what is left between them
		double rim = 0.0;		  // Hz, of the aryepiglottic folds, the rim of the tube above; 0 when they stand apart
		double rimmed = 0.0;	  // m, half of what is left between them and the epiglottis, less than nothing when pressed on it
		double firm = 1.0;		  // of the gap, what is left of it while the voice does not beat yet (OnsetGrip)
		double weight = 1.0;	  // of the soft layers of the folds, how deep they are against those of this person
		VoiceFlesh flesh;
	};
}
