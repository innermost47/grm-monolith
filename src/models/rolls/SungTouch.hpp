// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/MouthMove.hpp"

namespace instrument
{
	// What a mouth that is played did while a phrase was recording, stamped with its place in the phrase.
	struct SungTouch
	{
		MouthMove move;
		double position = 0.0, song = 0.0; // quarter notes: in the phrase, and since it started, loops included
		int track = 0;
		int note = -1; // where the voice is now, as it is heard; none: silent
		bool startsRewrite = false; // see PhraseTouch
	};
}
