// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>

namespace instrument
{
	// What plays a track, and how it is written. One day the fields of a hand pan, the strings of a guitar.
	enum class RollKind { Steps, Piano, Drone, Strings, Count };
	inline constexpr int ROLL_KINDS = static_cast<int>(RollKind::Count);

	struct RollInfo
	{
		const char *name, *icon, *description;
	};

	inline constexpr std::array<RollInfo, static_cast<std::size_t>(ROLL_KINDS)> ROLLS{{
		{"Steps", "route-steps.svg", "One stroke a step, along the bars. For rhythms, and for figures that come back."},
		{"Piano roll", "piano-keys.svg", "Each note on its key, along time, as long as it is held. It suits any instrument."},
		{"Drone roll", "target-pitch.svg", "One breath, one line: its pitch is drawn, and what happens on it. For a didgeridoo, a singer, a bow."},
		{"Strings roll", "drone.svg", "Four open strings in turn, for ever. Pull each one in time and in force. For a tanpura."},
	}};
	inline constexpr const RollInfo &rollInfo(RollKind kind) { return ROLLS[static_cast<std::size_t>(kind)]; }
}
