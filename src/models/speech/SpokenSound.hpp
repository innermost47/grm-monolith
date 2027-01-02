// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/VowelSpot.hpp"

namespace instrument
{
	// What shuts a mouth, each by itself.
	enum Shutter { ShutLips, ShutTip, ShutBack, ShutRoot, SHUTTERS };

	// What a sound asks of an organ, and how firmly.
	struct Ask { double place = 0.0, strength = 0.0; };

	// One sound of a mouth, by what the organs do: a vowel is where they stand, a consonant a stroke laid over it. No language here.
	struct SpokenSound
	{
		static constexpr int ORGANS = 4; // jaw, tongue, its height, lips: as in MouthGesture. The larynx is the fifth.
		const char *symbol; // of the international phonetic alphabet, UTF-8
		bool vowel;
		// A vowel: where the organs stand, by whom; how far past it they aim when they hurry; how firmly.
		double stands[3][ORGANS + 1];
		double past[ORGANS], firm[ORGANS];
		// A consonant: from the folds (0) to the lips (44), slices of a man's mouth; what is left open (cm^2), over how many slices
		// on both sides; how long it lasts when nobody hurries (s).
		double place, area, behind, ahead, seconds;
		double obstacle; // how much louder its jet is than a free one
		double gap;		 // m, half of what is left behind the folds; less than nothing: as the voice holds them
		Shutter with;
		bool voiced, nose;
		double beats;	 // a second: a tip or a palate that flutters
		double widens;	 // m^3/s: how fast the throat grows behind a voiced closure, so that the folds keep beating (Westbury 1983)
		double second[3]; // another narrowing with it, at the root of the tongue: its place, how far it spreads, its area
		Ask taught[ORGANS]; // what people who were measured do meanwhile
		Ask held[ORGANS + 1]; // what the sound cannot do without
		bool teeth;			// it is the teeth that hiss: the jaw is there before and after it
		bool breathes;		// after a sound without voice, it has none either as it begins
		Ask palate;			// 0 shut, 1 as wide as the widest nasal vowel
		double usual;		// ms, how long it lasts in a sentence
		bool sided;			// the air goes by the two sides of the tongue
	};

	// One sound at its time.
	struct SoundOnTime
	{
		int sound = -1;		 // of SpokenSounds; none: silence
		double from = 0.0, to = 0.0; // s
		bool puffed = false; // it lets go with a breath
		bool placed = false; // a vowel, there on the map
		VowelSpot spot;
		int shape = -1; // the choice for just this occurrence
	};
}
