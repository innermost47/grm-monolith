// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/PlaceConstants.hpp"

namespace instrument::input
{
	constexpr int COUNT = place::COUNT - place::FIRST_INPUT;
	constexpr int CHANNELS = 16;
	constexpr const char *SOURCE = "source", *COMPRESSION = "compression";
	constexpr int channel(int code) { return (code - 1) % CHANNELS; }
	constexpr bool stereo(int code) { return code > CHANNELS; }
	constexpr int source(int channel, bool pair) { return 1 + channel + (pair ? CHANNELS : 0); }
	constexpr bool external(int p) { return p >= place::FIRST_INPUT && p < place::COUNT; }
	constexpr int visible = NUM_MODULES + COUNT;
	constexpr int placeAt(int i) { return i < NUM_MODULES ? i : place::FIRST_INPUT + i - NUM_MODULES; }
	inline const char *name(int p) { return external(p) ? (p == place::FIRST_INPUT ? "Audio In 1" : "Audio In 2") : MODULE_NAMES[p]; }
}
