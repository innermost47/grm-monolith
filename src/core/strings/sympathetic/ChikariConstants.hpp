// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument::chikari
{
	// Physical order on a seven-string sitar, KKSongs strings 5, 6, 7.
	// Standard steel diameters from Sitar Factory. See docs/SITAR-01.md.
	constexpr int PANCHAM = 0, SA = 1, HIGH_SA = 2, COUNT = 3;
	constexpr int PA_DEGREE = 4, PA_INTERVAL = 7;
	constexpr int OFFSETS[COUNT]{PA_INTERVAL - OCTAVE_SEMITONES, 0, OCTAVE_SEMITONES};
	constexpr double GAUGE_MM[COUNT]{0.28, 0.23, 0.23};
	constexpr auto ENABLE_ID = "chikari_enabled", PA_ID = "chikari_pa";
	constexpr int SWEEP = 36, REVERSE = 37, KEYS[COUNT]{38, 40, 41};
	// Freire et al. (SMC 2018), table 6. Guitar proxy, see docs/SITAR-01.md.
	constexpr double FAST_SECONDS = 0.005, SLOW_SECONDS = 0.0125;
}
