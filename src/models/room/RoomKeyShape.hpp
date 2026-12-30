// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// How near one module comes for each key. Values are stored in sessions: append only, never reorder.
	enum RoomKeyCurve
	{
		RoomKeyZone,	 // near in its own quarter of the keyboard
		RoomKeyNarrow,	 // in half of it
		RoomKeyWide,	 // in twice of it
		RoomKeyLowNear,	 // nearer and nearer towards the low keys
		RoomKeyHighNear, // towards the high ones
		RoomKeyAlways,	 // near everywhere, whatever the key
		RoomKeyDrawn	 // as a hand drew it
	};

	struct RoomKeyShape
	{
		// Of a drawn curve: one for each note when it comes back every octave.
		static constexpr int POINTS = OCTAVE_SEMITONES;

		int curve = RoomKeyZone;
		double phaseDegrees = 0.0;		 // moves the curve along the keyboard, a full turn being one of its repeats
		double period = MIDI_KEY_COUNT; // the keys after which it comes back
		double points[POINTS] = {};		 // evenly spread over a repeat: 0 near, 1 far

		// The ramps, and what is always near, are the same whatever the phase.
		static constexpr bool turns(int curve) { return curve < RoomKeyLowNear || curve == RoomKeyDrawn; }
	};
}
