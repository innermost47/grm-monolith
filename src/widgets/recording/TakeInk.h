// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeSession.h"
#include "models/window/ui.hpp"

// Draws the sound of a take as it is made now: what is heard in gold, faded, evened out and brought to its loudness, over the shade of
// what was played. What is cut out or silent stays in the shade.
class TakeInk
{
public:
	struct Frames // from the take to the picture, and back
	{
		std::int64_t from = 0, span = 1;
		float width = 1.0f;
		float x(std::int64_t at) const { return static_cast<float>(static_cast<double>(at - from) / static_cast<double>(span) * width); }
		std::int64_t at(float x) const { return from + static_cast<std::int64_t>(static_cast<double>(x) / width * static_cast<double>(span)); }
	};
	// One channel, or both together under the same outline (-1). Only what has to be painted again is.
	static void draw(juce::Graphics &g, const instrument::TakeSession &take, const Frames &frames, int channel, juce::Rectangle<float> lane, float strength);
};
