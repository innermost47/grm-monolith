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
	inline constexpr const char *ON = "feel", *BLANK = "feel_blank"; // of each module
	inline constexpr const char *SENSITIVITY = "feel_sensitivity", *THRESHOLD = "feel_threshold", *CURVE = "feel_curve", *TONE = "feel_tone";
	inline constexpr float THRESHOLD_DB = -48.0f, MIN_DB = -72.0f;
	inline constexpr float METER_DECAY = 0.96f; // per input window
	// The ear: octaves from 62.5 Hz, how narrow each is, and how far under the whole sound a stroke is still heard (-26 dB).
	inline constexpr int EAR_OCTAVES = 8;
	inline constexpr double EAR_LOWEST = 62.5, EAR_SHARPNESS = 1.41;
	inline constexpr float EAR_REACH = 0.05f;
	// Rises are logarithms. What any octave does by itself, what all of them must add up to beyond it, and how fast
	// and how far an octave that keeps wavering is doubted.
	inline constexpr float EAR_WAVERING = 0.1f, EAR_SURPRISE = 0.4f, EAR_DOUBT = 4.0f, EAR_HABIT = 0.03f, EAR_USUAL_MOST = 0.3f, EAR_SILENCE = 1.0e-6f;
	// In input windows. An attack leaps within PAST windows, strings that beat together do not. Its peak comes within RISE.
	inline constexpr int EAR_PAST_WINDOWS = 3, EAR_RISE_WINDOWS = 3;
	// Colour in octaves: the least span worth hearing, its glide per window (0.1 s) and how slowly old extremes fade (5 minutes).
	inline constexpr float COLOUR_REACH = 0.4f, COLOUR_GLIDE = 0.1f, COLOUR_FORGETTING = 3.3e-5f;
	inline constexpr int COLOUR_SETTLING = 50; // windows before its first colour is known, past the click of the attack
	// Most the colour can multiply the odds of the effort by, as a natural logarithm. The share the musician gives it.
	inline constexpr float COLOUR_DEPTH = 2.0f, TONE_SHARE = 0.5f;
	inline constexpr float SHOULDER = 4.0f; // how late the effort bends under its ceiling
}
