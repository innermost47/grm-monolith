// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/speech/MouthFlutter.hpp"
#include "models/speech/SpokenSound.hpp"
#include "models/winds/MouthGesture.hpp"

namespace instrument
{
	// A narrowing laid over the mouth: slices from the folds, how many it spreads over behind and ahead, how wide the way it leaves (cm), how far it has gone (0 to 1).
	struct MouthStroke { double place = 0.0, behind = 1.0, ahead = 1.0, width = 0.3, amount = 0.0; };

	// Two ways around a tongue whose middle is shut: the slice where it shuts, how many it spreads over behind and ahead, how far they are open (0 to 1).
	struct SideWays { double place = 30.0, behind = 2.0, ahead = 2.0, open = 0.0; };

	// What a mouth is asked for a millisecond.
	struct MouthOrder
	{
		MouthGesture organs;
		std::array<MouthStroke, SHUTTERS> strokes{};
		MouthFlutter flutter;  // what the breath may beat meanwhile
		double room = 0.0;	   // cm^2, what a vowel leaves open at least
		SideWays sides;		   // by the edges of the tongue
		double gap = 0.0;	   // m, half of what the cartilages leave behind the folds
		double jet = 0.0;	   // cm^2, of a narrowing that hisses without voice; none: 0
		double obstacle = 1.0; // how much louder a jet is there than a free one
		double piston = 0.0;   // m^3/s, taken by a throat that widens
	};

	// What the throat is doing meanwhile.
	struct GlottisNow
	{
		double modal = 4e-5;	// m, half the gap behind the folds of the plain voice of this person
		double push = 0.0;		// Pa, from the lungs
		double leak = 0.0;		// m^2, what stays open besides
		double length = 0.016;	// m, of the folds
	};
}
