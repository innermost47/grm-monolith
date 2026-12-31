// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where a player is in the music.
	struct BarClock
	{
		double seconds = 0.0; // of one bar, 0 when nothing beats time
		double bars = 0.0;	  // since the first one began
		double beats = 4.0;	  // in one bar
		double rest = -1.0;	  // s until the sentence being played ends, negative when nobody has written it
		bool heard = true;	  // the music plays: stopped, nobody hears its bars
	};
}
