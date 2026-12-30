// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument::feel
{
	// Times in seconds unless expressed in beats. Depth is a share of the written attack.
	inline constexpr double MIN_RESPONSE = 0.72, MAX_RESPONSE = 1.6, RESPONSE_BEATS = 2.0;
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
	inline constexpr float INPUT_DECAY = 0.92f;
	inline constexpr double INPUT_WINDOW = 0.01, INPUT_REST = 0.09;
	// The energy. Seconds: to reach a phrase that changes, to lose half of what a long climb left, and of a phrase in the ear. Steps per second.
	inline constexpr double REACTION = 1.2, MOMENTUM = 16.0, PHRASE = 1.5;
	inline constexpr int ENERGY_RATE = 100;
	// Fingers that land within TOGETHER are one stroke. A held key is remembered HELD times longer. Below BREATH strokes in the ear,
	// the phrase fades.
	inline constexpr double TOGETHER = 0.03, HELD = 4.0, BREATH = 0.5;
	// How busy: window, prior and learning in seconds, strokes per second of an unknown player, strokes that make a habit.
	inline constexpr double PACE = 4.0, PACE_PRIOR = 2.0, LEARNING = 180.0, USUAL_PACE = 3.0, HABITS = 600.0;
	inline constexpr double SWELL = 1.5, SWELLING = 0.3; // strokes per second a sound that swells is worth, and half of that, in odds
	// The way back lasts as the way up did. With nothing stored, a silence is over after a breath, LETTING_GO of a
	// phrase, and QUICK times the reaction brings the energy home. The more is stored, the closer to the slow way,
	// then the plateau while it lasts, both against MOMENTUM: half is lost after exactly that long. Seconds of playing that fill or empty it.
	inline constexpr double QUICK = 1.5, LETTING_GO = 0.35, REST_SHARE = 3.0, PLATEAU = 2.16, WARMING = 18.0;
	inline constexpr double HOLDING = 0.7, FULL = 0.9; // how much a full reserve holds back a phrase that softens, and how far from rest, in odds, fills it
	// In odds of effort: how far from its phrase a stroke is a surprise, and the furthest anyone goes. One surprise changes nothing, an
	// accompanist follows phrases: a second one in a row confirms it. REOPENED: what is left then of the opinion before them.
	inline constexpr double REOPENED = 0.25, ACCENT = 1.0, LIFT = 1.8;
	inline constexpr double FAINT = 0.05;	// presence of a hand below which its score is shown instead
	inline constexpr double STILL = 0.02;	// smaller lifts leave the stroke exactly as written
	inline constexpr double DIAL = 0.5;		// share of its room that a knob travels at the furthest lift
	inline constexpr double DRONE_ABOVE = 3.0, DRONE_LEAST = -60.0; // dB: a stroke over the drone it rests on, and a drone too low to count
	inline constexpr const char *ON = "feel", *BLANK = "feel_blank"; // of each module
	inline constexpr const char *LEAST_ID = "feel_min", *MIDDLE_ID = "feel_middle", *MOST_ID = "feel_max"; // of each module too
	// How much the others move a module that follows, how much one that leads moves the others: 0 not at all, 1 as it is, 2 twice.
	inline constexpr const char *HEED_ID = "feel_heed", *INFLUENCE_ID = "feel_influence";
	inline constexpr float MOST_SHARE = 2.0f;
	inline constexpr float LEAST = 0.15f, MOST = 0.85f; // what the energy makes of a stroke written halfway, at its lightest and at its firmest
	inline constexpr double DEEPEST_REST = 0.4; // share of the way down that a soft drone may ask
	inline constexpr const char *SENSITIVITY = "feel_sensitivity", *THRESHOLD = "feel_threshold", *CURVE = "feel_curve", *TONE = "feel_tone";
	inline constexpr const char *REACTION_ID = "feel_reaction", *AFTERGLOW_ID = "feel_afterglow", *DEPTH_ID = "feel_depth" /* retired */, *REST_ID = "feel_rest", *LEARNS_ID = "feel_learns";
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
	inline constexpr double FAINT_FADER = 1.0e-3; // a module whose level is lower is not heard at all
	// An instrument gives in its sound about half of what the hand puts in the key, in odds: a sitar, a sarod, a piano, a flute of the
	// presets give 0.45 to 0.55. GIVEN brings it back to the hand. SCALES: how many strokes tell how loud an instrument is.
	inline constexpr double GIVEN = 2.0, SCALES = 32.0;
	inline constexpr float HAND_THRESHOLD_DB = -100.0f; // a voice has no hiss to be told from
	inline constexpr double FAINTEST = 0.01, FAINTEST_HAND = 1.0e-5; // efforts below are all the same
	inline constexpr int KEYED_RISE_WINDOWS = 20; // a flute speaks later than a string
	inline constexpr int EAR_LATE_WINDOWS = 20; // how long the sound of a key may be waited for
	// Colour in octaves: the least span worth hearing, its glide per window (0.1 s) and how slowly old extremes fade (5 minutes).
	inline constexpr float COLOUR_REACH = 0.4f, COLOUR_GLIDE = 0.1f, COLOUR_FORGETTING = 3.3e-5f;
	inline constexpr int COLOUR_SETTLING = 50; // windows before its first colour is known, past the click of the attack
	// Most the colour can multiply the odds of the effort by, as a natural logarithm. The share the musician gives it.
	inline constexpr float COLOUR_DEPTH = 2.0f, TONE_SHARE = 0.5f;
	inline constexpr float SHOULDER = 4.0f; // how late the effort bends under its ceiling
}
