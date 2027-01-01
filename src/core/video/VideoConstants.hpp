// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::video
{
	inline constexpr int PICTURES = 30;					 // a second
	inline constexpr int WIDEST = 2560, HIGHEST = 1440;	 // pixels: a larger window is filmed smaller
	inline constexpr double BITS = 0.2;					 // for each pixel of each picture: thin letters stay sharp
	inline constexpr int LEAST_BITS = 6000000;			 // a second
	inline constexpr int SOUND_BYTES = 24000;			 // a second of AAC, the most that Windows makes
	inline constexpr int EVERY_MS = 4;					 // how often a film looks for what is due
	inline constexpr double LATE = 0.1;					 // s: further behind, pictures are left out rather than the sound kept waiting
	inline constexpr double TICKS = 1.0e7;				 // of the clock of a film, a second
}
