// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// One instrument of a set: its own level, its own spot in the room and its own share of the keys.
	struct Stand
	{
		double level = 1.0;
		double pan = 0.0;
		double distance = ROOM_SOURCE_DISTANCE_DEFAULT; // m, from the listener
		int lowKey = MIDI_NOTE_MIN, highKey = MIDI_NOTE_MAX;
		bool hearsKey(int key) const { return key >= lowKey && key <= highKey; }
	};
}
