// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "light/PitchColour.h"

namespace instrument::light
{
	// Light, as a screen is asked to show it.
	inline juce::Colour screenColour(const LinearColour &c)
	{
		return juce::Colour::fromFloatRGBA(PitchColour::encoded(c.r), PitchColour::encoded(c.g), PitchColour::encoded(c.b), 1.0f);
	}
}
