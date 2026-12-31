// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/light/PaintBrush.hpp"

namespace instrument
{
	// Something the musician did while a phrase was recording, stamped with its place in the phrase.
	struct PhraseTouch
	{
		static constexpr int ERASE_STEP = -1, ERASE_NOTES = -2; // crossings in the same queue as the keys
		int target = 0;		   // the knob (LfoTarget), NOTE_LANE or a crossing
		double position = 0.0; // quarter notes in the phrase
		double song = 0.0;	   // quarter notes since the phrase started, loops included
		float value = 0.0f;	   // the knob in its own units, or the velocity (0: the key is released)
		int note = 0;
		int track = 0;
		bool startsRewrite = false; // first key of a pass, possibly brought back to the grid
		int pattern = -1; // the pattern crossed by an erase event
		double through = 0.0; // last onset covered by this sample
		PaintBrush paint{};
		int word = -1; // the syllable that key sang, of the text of its module (KeyText)
		bool holds = false; // or only its vowel, with the key before
	};
}
