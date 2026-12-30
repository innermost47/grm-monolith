// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

// The snake in a line painted with Animate. What it does is in Serpent.h. REACH, CALM, SLOW and QUICK are to be judged by ear.
namespace instrument::serpent
{
	inline constexpr double REACH = 3.0;			// semitones: the furthest its widest coil goes
	inline constexpr double COILS = 1.0 / 0.72;		// undulations on its body, the same at any speed
	inline constexpr double SLOW = 0.25, QUICK = 1.0; // undulations in a beat, as it falls asleep and at full vigour
	inline constexpr double APPETITE = 0.75;		// what the firmest stroke gives of the vigour it lacks
	inline constexpr double CALM = 8.0, LIES_DOWN = 0.75; // beats that its vigour lasts, and once the song has stopped
	inline constexpr double SPREAD = 0.5;			// beats that a change takes from its head to its tail
	inline constexpr double RATE = 240.0;			// steps in a second
	inline constexpr double GLIDE = 0.012;			// seconds that a voice takes to join it when its line is freed, held or moved
	inline constexpr float SEEN = 1.0e-3f;			// semitones below which it looks at rest
}
