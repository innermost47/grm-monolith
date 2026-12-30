// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/gestures/GestureShape.hpp"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// The automatic curves of the phrase editor, taken from GRM Studio's Feel: the common ones, then those of a
	// didgeridoo player for the breath, the tongue, the voice and the nose.
	class GestureShapes
	{
	public:
		static const std::vector<GestureShape> &common();
		static const std::vector<GestureShape> &of(int target); // offered after the common ones
		// Writes the shape over [from, to] between two travels (a switch goes on and off).
		static void write(Phrase &phrase, int target, const GestureShape &shape, double from, double to, double barQuarters, float low, float high);
	};
}
