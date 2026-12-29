// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument::feel
{
	// Times in seconds unless expressed in beats. Depth is a share of the written attack.
	inline constexpr double MIN_RESPONSE = 0.72, MAX_RESPONSE = 1.6, RESPONSE_BEATS = 2.0;
	inline constexpr float SOLO_DEPTH = 0.49f, ENSEMBLE_DEPTH = 0.13f;
	inline constexpr double AFTERGLOW = 8.0, MEMORY = 60.0, JOIN_GAP = 0.55;
	inline constexpr int HISTORY = 256;
	// Segments between the two pins, integration frequency (Hz) and pitch excursion (semitones).
	inline constexpr int SEGMENTS = 12;
	inline constexpr double WAVE_RATE = 240.0, EXCURSION = 0.48;
	// Reference time of the player's touch in phrase memories. Numerical rest floor.
	inline constexpr double HABIT = 16.0, REST_ENERGY = 1.0e-9;
	inline constexpr int MIDDLE = A4_MIDI_NOTE / OCTAVE_SEMITONES * OCTAVE_SEMITONES;
	// Dimensionless stiffness of the written line, and the reach of a local substitution.
	inline constexpr double WRITING = 0.18;
	inline constexpr int REACH = 3, PARTIALS = 8;
	inline constexpr double HOLD_DELAY = 0.18;
	inline constexpr float HOLD = 0.55f, CONTINUATION = 0.65f, INPUT_DECAY = 0.92f;
	inline constexpr double INPUT_WINDOW = 0.01, INPUT_REST = 0.09;
	inline constexpr float INPUT_FLOOR = 0.008f, INPUT_RISE = 1.8f, INPUT_SCALE = 4.0f;
}
