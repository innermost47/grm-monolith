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
			phase = 0.0;
		else if (beatSeconds > 0.0)
			phase = std::fmod(phase + elapsedSeconds / beatSeconds, 1.0);
		heard = place;
	}
	bool lit() const { return phase < 0.5; }

private:
	int heard = -1;
	double phase = 0.0;
};
