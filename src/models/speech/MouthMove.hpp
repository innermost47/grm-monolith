// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/Syllable.hpp"

namespace instrument
{
	// One thing a mouth is asked to do as its keys go down and up.
	struct MouthMove
	{
		enum class What
		{
			Say,   // the voice, at the height of whoever speaks where no note is held
			Sing,  // a note, with what the mouth holds
			Leave, // that note
			Rest   // nothing is held any more
		};
		What what = What::Rest;
		Syllable words;
		bool instead = false;  // it corrects what the fingers had just begun
		int note = -1;		   // as it was played
		double velocity = 0.0; // of a finger that opens the mouth or plays a note: an accent. 0: as before
	};
}
