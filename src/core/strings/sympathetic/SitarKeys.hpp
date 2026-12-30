// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include <string>

namespace instrument::sitar
{
	// Stable gesture order, independent of the key chosen by the player.
	constexpr int ROW = 7, COUNT = ROW + tarab::CAPACITY;
	constexpr int DEFAULTS[ROW]{chikari::SWEEP, chikari::REVERSE, chikari::KEYS[0],
		chikari::KEYS[1], chikari::KEYS[2], tarab::FORWARD_KEY, tarab::BACKWARD_KEY};
	constexpr int defaultKey(int gesture)
	{
		return gesture < ROW ? DEFAULTS[gesture] : tarab::FIRST_KEY + gesture - ROW;
	}

	inline std::string id(int gesture) { return "sitar_key_" + std::to_string(gesture + 1); }
	inline std::string label(int gesture)
	{
		constexpr const char *names[ROW]{"Chikari high to low", "Chikari low to high", "Lower Pa",
			"Sa", "Upper Sa", "Tarab forward", "Tarab reverse"};
		return gesture < ROW ? std::string(names[gesture]) : "Tarab row " + std::to_string(gesture - ROW + 1);
	}
}
