// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::mixer
{
	// Strips before the master: the modules first, then the places of the audio inputs and of the instruments to come.
	constexpr int CHANNELS = 16;
	// Per module, and of the session: what is heard of the whole module, whoever plays it.
	constexpr const char *MUTE_ID = "mute", *SOLO_ID = "solo";
	constexpr double GATE_SMOOTHING = 0.005; // share of the way at each sample: a mute is a 4 ms fade, never a click
}
