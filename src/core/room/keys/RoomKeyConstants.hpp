// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <iterator>
#include <string>
#include <vector>
#include "core/engine/CoreConstants.hpp"

namespace instrument::roomkeys
{
	// Per module, on top of the phase shared by the whole room.
	constexpr const char *PREFIX = "room_key_";
	constexpr const char *CURVE_ID = "room_key_curve";
	constexpr const char *PHASE_ID = "room_key_phase";
	constexpr const char *REPEATS_ID = "room_key_repeats";
	inline std::string pointId(int point) { return "room_key_point" + std::to_string(point + 1); } // of a drawn curve: 0 near, 1 far
	inline std::vector<std::string> suffixes() // all that a module has
	{
		std::vector<std::string> all{CURVE_ID, PHASE_ID, REPEATS_ID};
		for (int k = 0; k < OCTAVE_SEMITONES; ++k)
			all.push_back(pointId(k));
		return all;
	}
	// The switch, the depth and the turn that the four modules share: each scene has its own, as it has its own curves.
	inline bool isOfScene(const std::string &id) { return id == ROOM_KEY_ID || id == ROOM_KEY_DEPTH_ID || id == ROOM_KEY_PHASE_ID; }
	inline bool isCurve(const std::string &suffix) { return suffix.rfind(PREFIX, 0) == 0; }
	// In the order of RoomKeyCurve.
	constexpr const char *CURVES[] = {"Zone", "Narrow zone", "Wide zone", "Low keys near", "High keys near", "Always near", "Drawn"};
	// How often a curve comes back along the keyboard.
	constexpr int TIMES[] = {1, 2, 3, 4, 6, 8};
	constexpr const char *REPEATS[] = {"Once", "Twice", "3 times", "4 times", "6 times", "8 times", "Every octave"};
	constexpr int EVERY_OCTAVE = static_cast<int>(std::size(TIMES));
	// The keys after which it does.
	inline double period(int repeats)
	{
		return repeats >= 0 && repeats < EVERY_OCTAVE ? static_cast<double>(MIDI_KEY_COUNT) / TIMES[repeats] : OCTAVE_SEMITONES;
	}
}
