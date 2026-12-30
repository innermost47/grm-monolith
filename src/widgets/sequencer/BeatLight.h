// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>

// What waits for its bar blinks with the song: lit on the first half of each beat.
class BeatLight
{
public:
	// `place` is that of the song (SongPlace, packed), -1 at rest; `beatSeconds` how long a beat lasts.
	void advance(double elapsedSeconds, int place, double beatSeconds)
	{
		if (place != heard)
			since = 0.0;
		else if (beatSeconds > 0.0)
			since += elapsedSeconds / beatSeconds;
		heard = place;
	}
	bool lit() const { return since - std::floor(since) < 0.5; }
	double phase() const { return since < 1.0 ? since : 1.0; } // of the beat of the song, that waits for the next one

private:
	int heard = -1;
	double since = 0.0; // beats
};
