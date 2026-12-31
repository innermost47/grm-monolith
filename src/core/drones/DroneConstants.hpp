// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/drones/DronePlay.hpp"

namespace instrument::drones
{
	constexpr const char *ON_ID = "drones", *START_ID = "drone_start", *AFTER_ID = "drone_after", *STRENGTH_ID = "drone_strength";
	enum Start { FromKeys = 0, WithPlaying = 1 };
	constexpr const char *STARTS[] = {"From their keys", "With the playing"};
	constexpr double AFTER = 2.0, LONGEST_AFTER = 20.0; // s
	constexpr double STRENGTH = 70.0;					// %
	constexpr const char *NONE = "None";				// the first line of their menus: a pitch is one further
	inline std::string keyId(int drone) { return "drone" + std::to_string(drone + 1) + "_key"; }
	inline std::string noteId(int drone) { return "drone" + std::to_string(drone + 1) + "_note"; }
}
