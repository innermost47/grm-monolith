// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/HeldInstrument.hpp"

namespace ui
{
	// A player as they are drawn, now.
	struct MusicianPose
	{
		HeldInstrument held = HeldInstrument::Nothing;
		juce::Colour colour;
		float air = 0.4f;	 // in their lungs, a share of what they hold
		float energy = 0.0f; // of what sounds, 0 to 1
		bool sings = false, bows = false;
		bool playing = true; // the module is on
	};
}
