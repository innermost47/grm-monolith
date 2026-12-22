// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::keyrange
{
	// The part of the keyboard that plays a module, and the octave it plays there.
	constexpr const char *LOW_ID = "key_low", *HIGH_ID = "key_high", *OCTAVE_ID = "key_octave";
	constexpr int OCTAVES = 4; // up or down
	constexpr const char *OCTAVE_NAMES[2 * OCTAVES + 1] = {"-4 oct", "-3 oct", "-2 oct", "-1 oct", "As played", "+1 oct", "+2 oct", "+3 oct", "+4 oct"};
}
