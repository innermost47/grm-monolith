// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/speech/Syllable.hpp"
#include "models/speech/VowelSpot.hpp"

namespace instrument
{
	// How a sequencer step plays its module, besides its note and its velocity.
	struct StepTouch
	{
		// What the step's curves do to the knobs they aim at: `share` of the knob's setting.
		struct Knob
		{
			int target = 0; // see StepCurves
			float share = SEQ_CURVE_DEFAULT;
		};

		double strikeZone = SEQ_ARTICULATION_INHERIT;
		double hardness = SEQ_ARTICULATION_INHERIT;
		std::array<Knob, SEQ_CURVES> knobs{};
		bool onBody = false; // a hand is on the body itself, even when this key has another use
		bool byMouth = false; // the key is what it is to a mouth (MouthKey), and not a note
		bool placed = false;  // then, a vowel anywhere on the map
		VowelSpot vowel;
		Syllable words;		// what the note says, for whoever sings words
		double lead = -1.0; // s until its vowel is wanted; less than nothing: at once (Utterance)
	};
}
