// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/tuning/Tuning.h"

namespace instrument
{
	// How far each of the twelve notes, from C, sits from equal temperament, in semitones, the same in every octave.
	struct Temperament
	{
		std::array<double, OCTAVE_SEMITONES> offset{};

		double note(int key) const { return key + offset[static_cast<size_t>(Tuning::pitchClass(key))]; }
		double frequency(int key) const { return Tuning::noteFrequency(note(key)); }
		// The key's frequency over its equal-tempered one.
		double ratio(int key) const { return frequency(key) / Tuning::noteFrequency(key); }
		bool operator==(const Temperament &other) const { return offset == other.offset; }
		bool operator!=(const Temperament &other) const { return !(*this == other); }
	};
}
