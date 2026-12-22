// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "core/CoreConstants.hpp"

namespace instrument::temperament
{
	// The Holdrian comma, a 53rd of an octave (22.64 cents): the unit of Turkish makam theory, nine to the whole tone.
	constexpr double COMMAS_PER_OCTAVE = 53.0;
	constexpr double COMMA_SEMITONES = SEMITONES_PER_OCTAVE / COMMAS_PER_OCTAVE;
	// A little over a semitone each way: any degree between two keys can be reached from either.
	constexpr double MAX_COMMAS = 5.0;

	// The knob of one pitch class, 0 for C.
	inline std::string commaId(int pitchClass) { return "tune_" + std::to_string(pitchClass); }
}
