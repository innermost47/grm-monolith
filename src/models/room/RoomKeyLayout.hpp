// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/room/RoomKeySetting.hpp"

namespace instrument
{
	// How the keys move the four modules, as a whole and under a name.
	struct RoomKeyLayout
	{
		std::string name;	   // in the list
		std::string shortName; // on a button
		std::string family;	   // the list groups them
		std::array<RoomKeySetting, NUM_MODULES> modules{};
		double phase = 0.0;					   // degrees, of the whole room
		double depth = ROOM_KEY_DEPTH_DEFAULT; // how far a module goes, 1 for the wall

		RoomKeyShape shape(int module) const { return modules[static_cast<std::size_t>(module)].shape(phase); }
		bool sameAs(const RoomKeyLayout &other) const
		{
			for (std::size_t m = 0; m < modules.size(); ++m)
				if (!modules[m].sameAs(other.modules[m]))
					return false;
			return std::abs(phase - other.phase) <= RoomKeySetting::SAME_PHASE && std::abs(depth - other.depth) <= RoomKeySetting::SAME_POINT;
		}
	};
}
