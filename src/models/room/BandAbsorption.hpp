// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// An absorption coefficient per room octave band (ROOM_BAND_CENTRES_HZ).
	using BandAbsorption = double[ROOM_BANDS];
}
