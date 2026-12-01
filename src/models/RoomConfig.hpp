// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	struct RoomConfig
	{
		int line_lens[ROOM_LINES] = {1499, 1951, 2551, 3187};
		double g[ROOM_LINES] = {0.85, 0.85, 0.85, 0.85};
		int ddelay = 280;
		double direct_gain = 0.5;
		double wet = 0.25;
		double air_a = 0.2;
	};
}
