// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/Pronunciation.hpp"

namespace instrument
{
	// How someone says their words, by what their muscles, their breath and their teeth do.
	struct SpeechManner
	{
		double articulation = 0.5; // 0 to 1, from a lazy mouth that chews its words to one that reaches every place; half: as people were measured
		double push = 0.0;		   // 0 to 1, how much harder the belly pushes behind a consonant
		double release = 1.0;	   // of the time people were measured to take from the opening of a p, a t or a k to the voice
		double sides = 1.0;		   // 0 to 1, how much of an l goes by the two sides of the tongue, whose tip then shuts the middle
		double endings = 0.5;	   // 0 to 1, how long the breath of a last p, t or k is heard
		double teeth = 0.5;		   // 0 to 1, from rows far apart to rows that nearly touch; half: their own
		double tremble = 1.0;	   // of what nerves do to muscles that hold still
		double weight = 0.5;	   // 0 to 1, from thin light folds to thick heavy ones; half: as they are
		double room = 0.6;		   // 0 to 1, how much way a vowel keeps at its narrowest: too little, and the air that is held back stills the folds
		double blend = 0.6;		   // 0 to 1, how much of a consonant lets the tongue go to its vowel already
		double quick = 0.75;	   // 0 to 1, how fast what shuts the mouth arrives and lets go; half: as it was first set
		double tip = 0.5;		   // 0 to 1, where the tip of the tongue hisses, from the teeth to further back; half: where it was found
		double groove = 0.5;	   // 0 to 1, from a flat tongue to a thin deep groove under an s; half: as it was found
		double murmur = 1.0;	   // of how much the throat widens behind a b, a d, a g, so that the folds go on
		double attack = 0.4;	   // 0 to 1, how hard the belly loads the breath behind a shut mouth, or before a bare vowel, and lets it go at once
		double ready = 0.7;		   // 0 to 1, how much of its first consonant a mouth has made already when it is asked to speak after a silence
		double seal = 1.0;		   // 0 to 1, how firmly the soft palate shuts the nose behind a consonant that needs its pressure
		PronunciationSettings pronunciation{}; // each from the written sound (0) to its variant (1)
	};
}
