// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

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
		RoomKeyAlways	 // near everywhere, whatever the key
	};

	struct RoomKeyShape
	{
		int curve = RoomKeyZone;
		double phaseDegrees = 0.0; // moves the zone along the keyboard, a full turn being the whole of it
	};
}
