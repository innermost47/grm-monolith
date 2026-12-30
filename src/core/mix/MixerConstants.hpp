// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <string>
#include "core/modules/PlaceConstants.hpp"
#include "models/modules/Settings.hpp"

namespace instrument::mixer
{
	// Strips before the master, one a place: the modules first, then the instruments and the audio inputs to come.
	constexpr int CHANNELS = place::COUNT;
	constexpr double METER_MEMORY_SECONDS = 0.18; // recent contributions to the shared reflections
	// Per module, and of the session: what is heard of the whole module, whoever plays it.
	constexpr const char *MUTE_ID = "mute", *SOLO_ID = "solo";
	constexpr const char *LEVEL_ID = "out_mix", *MASTER_ID = "coup_level"; // the faders: one per module, and that of the whole
	// How loud the sound of a module is by itself, before the mixer: it goes with that sound, wherever it is taken.
	constexpr const char *GAIN_ID = "gain";
	constexpr double MOST_GAIN = 24.0; // dB, either way
	inline bool isLevel(const std::string &id)
	{
		static const std::string level = std::string("_") + LEVEL_ID, gain = std::string("_") + GAIN_ID;
		const auto ends = [&id](const std::string &with) { return id.size() > with.size() && id.compare(id.size() - with.size(), with.size(), with) == 0; };
		return id == MASTER_ID || ends(level) || ends(gain);
	}
	// What leaves a module, to the listener and to the room.
	inline float levelOf(const Settings &settings, const std::string &modulePrefix)
	{
		return settings[modulePrefix + LEVEL_ID] * std::pow(10.0f, settings[modulePrefix + GAIN_ID] / 20.0f);
	}
	constexpr double GATE_SMOOTHING = 0.005; // share of the way at each sample: a mute is a 4 ms fade, never a click
}
