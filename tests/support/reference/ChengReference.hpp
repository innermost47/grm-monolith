// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/piano/PianoConstants.hpp"

namespace grmtest::cheng
{
	// Tian Cheng, Fig. 4.1(b), p. 76. Vector graph coordinates relative to
	// the 1e-4 tick in units of 1/77 decade. See docs/STR-10.md.
	constexpr int MISSING = -999;
	constexpr int VERTICES = 81;
	constexpr double ORIGIN_DEX = -4.0, TICKS_PER_DECADE = 77.0;
	constexpr std::array<int, instrument::piano::KEY_COUNT> ORDINATES{
		43, 37, 31, 26, 18, 16, 12, 11, 8, 7, 5,
		3, 0, 0, -1, 0, 0, 1, 1, 2, MISSING, MISSING,
		MISSING, 2, 3, 5, 8, MISSING, 12, MISSING, 12, 13, 15,
		19, 22, 27, 31, 34, 37, 40, 42, 45, 49, 52,
		55, 58, 62, 65, MISSING, 71, 74, 76, 80, 84, 88,
		92, 95, 98, 101, 104, 107, 111, 114, 116, 119, 122,
		124, 127, 132, 137, 141, 145, 150, 152, 155, 159, 162,
		164, 169, MISSING, 173, 174, 177, 176, 177, 176, 175, 173
	};
	// Uniform rounding within one step. A sensitivity model only.
	constexpr double UNIFORM_VARIANCE = 1.0 / 12.0;
	constexpr double FLETCHER_STEP_HZ = 1.0;
	// STR-10 snapshots for the unmodified Parlour instrument and the transfer experiment.
	constexpr std::array<double, instrument::piano::MAX_STRINGS> RAW_RMS{0.276473, 0.111233, 0.057960};
	constexpr std::array<double, instrument::piano::MAX_STRINGS> TRANSFER_RMS{0.126900, 0.019914, 0.058644};
}
