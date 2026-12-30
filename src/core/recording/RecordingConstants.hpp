// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument::recording
{
	inline constexpr int CHANNELS = 2;
	inline constexpr double FEED_SECONDS = 8.0;			// how long a disk may keep the take waiting before any of it is lost
	inline constexpr int BLOCK = 4096;					// frames written or read at once
	inline constexpr int EVERY_MS = 15;					// how often the thread of a file looks for more
	inline constexpr double SAVED_EVERY = 1.0;			// s: a power cut loses no more than that
	inline constexpr std::int64_t KEPT_FREE = 64 << 20; // bytes: the take ends before the disk is full, and its end can still be written
	inline constexpr int PEAKS_PER_SECOND = 50, PEAKS = 1024;
	inline constexpr double AHEAD_SECONDS = 1.5;		// read before it is heard
	inline constexpr double GLIDE_SECONDS = 0.006;		// a take that is played comes and leaves in that time, never at once
	inline constexpr double COVER_SECONDS = 0.08;		// what is played gives way to a take that is heard alone
	inline constexpr int LOOK_MS = 2000;				// how often the folder is looked at while its list is in sight
	inline constexpr int LONGEST_NAME = 120;			// characters: room is left for the folders in front of it
}
