// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/light/LinearColour.hpp"

namespace instrument::light
{
	// The colour of a pitch: that of the light which oscillates forty octaves higher. The visible octave is just wide enough
	// for one of music, so every C is the same green, every A the same orange. Loudness, not pitch, makes it bright: all the
	// colours have the same lightness and are as vivid as a screen shows them.
	class PitchColour
	{
	public:
		static LinearColour of(double hz);
		static double hueOf(double hz);						// of OKLCH, radians
		static float encoded(float linear);					// sRGB, from light to what a screen is sent
		static LinearColour developed(LinearColour light, float exposure); // any amount of light into 0..1, hues kept
	};
}
