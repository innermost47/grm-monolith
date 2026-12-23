// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument::mixer
{
	// Strips before the master: the modules first, then the places of the audio inputs and of the instruments to come.
	constexpr int CHANNELS = 16;
	// Per module, and of the session: what is heard of the whole module, whoever plays it.
	constexpr const char *MUTE_ID = "mute", *SOLO_ID = "solo";
	constexpr const char *LEVEL_ID = "out_mix", *MASTER_ID = "coup_level"; // the faders: one per module, and that of the whole
	inline bool isLevel(const std::string &id)
	{
		static const std::string level = std::string("_") + LEVEL_ID;
		return id == MASTER_ID || (id.size() > level.size() && id.compare(id.size() - level.size(), level.size(), level) == 0);
	}
	constexpr double GATE_SMOOTHING = 0.005; // share of the way at each sample: a mute is a 4 ms fade, never a click
}
