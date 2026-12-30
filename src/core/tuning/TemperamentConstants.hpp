// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "core/engine/CoreConstants.hpp"

namespace instrument::temperament
{
	// The Holdrian comma, a 53rd of an octave (22.64 cents): the unit of Turkish makam theory, nine to the whole tone.
	constexpr double COMMAS_PER_OCTAVE = 53.0;
	constexpr double COMMA_SEMITONES = SEMITONES_PER_OCTAVE / COMMAS_PER_OCTAVE;
	constexpr double COMMA_CENTS = 100.0 * COMMA_SEMITONES;
	// A little over a semitone each way: any degree between two keys can be reached from either.
	constexpr double MAX_COMMAS = 5.0;

	constexpr const char *PREFIX = "tune_";
	// The note a module's scale is counted from, 0 for C.
	constexpr const char *TONIC_ID = "tune_tonic";
	// The knob of one degree of a module's scale, 0 for its tonic. Without the prefix of a module: that of the one scale the
	// whole plugin shared until 0.6.4, counted from C, kept for the sounds that carry it.
	inline std::string degreeId(int degree) { return PREFIX + std::to_string(degree); }
	inline bool isScale(const std::string &suffix) { return suffix.rfind(PREFIX, 0) == 0; }
}
