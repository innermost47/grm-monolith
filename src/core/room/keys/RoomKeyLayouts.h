// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/room/RoomKeyLayout.hpp"

namespace instrument
{
	// The layouts of the key distances that come with the plugin. The first one is what a new session has.
	class RoomKeyLayouts
	{
	public:
		static const std::vector<RoomKeyLayout> &all();
	};
}
