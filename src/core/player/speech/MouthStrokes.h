// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/MouthOrder.hpp"
#include "models/winds/AirwayShape.hpp"

namespace instrument
{
	// The narrowings of the consonants, laid over the mouth of a vowel: what is heard and what is drawn.
	class MouthStrokes
	{
	public:
		static void put(AirwayShape &mouth, const std::array<MouthStroke, SHUTTERS> &strokes);
	};
}
