// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <JuceHeader.h>

namespace ui
{
	// A point of the drawing that is pulled: the knob each direction turns ("" for none), and the way that takes the knob
	// through its whole travel (negative when it goes the other way round: up is negative in a drawing).
	struct BodyHandle
	{
		juce::Point<float> at;
		std::string across, along; // knob suffixes: pulled sideways, pulled up or down
		float acrossSpan = 1.0f, alongSpan = 1.0f;
	};
}
