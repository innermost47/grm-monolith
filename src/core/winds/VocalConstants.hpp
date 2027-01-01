// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/Singer.hpp"

namespace instrument::vocal
{
	enum Style { Choir, Solo, Overtone, Legacy, Words, StyleCount };
	constexpr const char *STYLE_ID = "voice_style";
	// The ventricular folds, above the vocal folds. Squeezed (khoomii): brought near, they narrow the way out.
	// Kargyraa: nearer still and slack, they are thrown apart by every other puff, hence the octave below (Sakakibara et
	// al., 144th ASA meeting, 2002). Their own frequency against the note's, and half the distance left between them, are
	// estimates: the octave holds over a man's range, nothing imposes it.
	enum Throat { ClearThroat, Squeezed, Kargyraa, ThroatCount };
	struct Squeeze { double rate, apart; }; // -, m
	constexpr Squeeze SQUEEZES[ThroatCount] = {{0.0, 0.0}, {1.0, 4e-4}, {0.36, 1.2e-4}};
	// The same for folds in slices, which meet little by little and hold each other less: pressed together and slacker still, both pairs keep to
	// every other puff from 82 to 196 Hz, whatever the breath (measured on the model, ThroatTest).
	constexpr Squeeze WORDS_SQUEEZES[ThroatCount] = {{0.0, 0.0}, {1.0, 4e-4}, {0.23, -0.25e-4}};
	constexpr const char *THROAT_ID = "voice_throat";
	constexpr const char *THROATS[ThroatCount] = {"Clear throat", "Squeezed throat", "Kargyraa - octave below"};
	constexpr const char *SINGER_ID = "voice_singer";
	constexpr const char *SINGERS[SINGER_COUNT] = {"Man", "Woman", "Child"};
	// m, from the glottis to the lips. The man's is the reference of the formants below. A woman's: 14.1 cm
	// (Goldstein 1980). A child's: an estimate, from their third formants against a man's.
	constexpr double TRACT_LENGTHS[SINGER_COUNT] = {0.17, 0.141, 0.125};
	constexpr const char *AIR_ID = "voice_air";
	// A sound without this knob predates it, and its LFO targets with it.
	constexpr const char *HARMONIC_ID = "voice_overtone";
	constexpr const char *HARMONIC_NAME = "Harmonic";
	constexpr const char *STYLES[StyleCount] = {"Choir", "Solo", "Overtone", "Legacy (0.6.0)", "Singing words"};

	// Pitch of a singer. The drift is the flutter of Klatt & Klatt ("Analysis, synthesis, and perception of voice
	// quality variations among female and male talkers", JASA 87, 1990): three slow sines, here at their 25 % setting.
	constexpr double DRIFT_RATES_HZ[] = {12.7, 7.1, 4.7};
	constexpr double DRIFT_DEPTH = 0.25 / 50.0; // of the frequency, for each sine
	constexpr double DRIFT_SINGER_OFFSET = 3.7; // s, between two singers of a section
	// A solo vibrato is wider than that of a section, and comes once the note is settled. The depth, its onset, the
	// slide and the scoop are estimates.
	constexpr double SOLO_VIBRATO_CENTS = 45.0;
	constexpr double VIBRATO_DELAY_SECONDS = 0.35, VIBRATO_GROWTH_SECONDS = 0.6;
	constexpr double VIBRATO_RATE_SPREAD = 0.05; // from one singer of a section to the next
	constexpr double SLIDE_SECONDS = 0.045;		 // time constant, from one note to the next
	constexpr double SCOOP_CENTS = 70.0;		 // how far under the note a singer starts
	constexpr int PITCH_REFRESH_SAMPLES = 16;
	// How a singer holds the glottis, estimates. The breath, against the least that makes a voice, over the player's effort:
	// slack ventricular folds only follow a light one. Half the gap behind a man's folds, breathy to pressed.
	constexpr double BREATH_SOFT = 1.7, BREATH_LOUD = 4.5, GROWL_BREATH_SOFT = 2.6, GROWL_BREATH_LOUD = 3.5;
	constexpr double CHOIR_BREATH_STAGGER = 0.2; // each singer of a section starts with that much less air than the one before
	constexpr double OVERTONE_BREATH = 1.6; // times a plain voice's: throat singers push
	constexpr double GAP_BREATHY = 1e-4, GAP_PRESSED = 1e-5; // m
	constexpr double GAP_EASY = 4e-5; // m, half the gap of a man who sings at ease, neither breathy nor pressed: folds in slices hold theirs against it
	constexpr double GAP_PARTS = 2.0; // and part or press by the square of it, for theirs beat wider (estimate)
	// From the airway's units to the engine's: what the strongest resonances take from a flow and give the lips, so that
	// their shapes stay near 1 there, where the springs between bodies attach; and the level of a pressure.
	constexpr double FLOW_COUPLING = 1e5, LIP_COUPLING = 200.0, PRESSURE_LEVEL = 120.0;
	// Whoever says words speaks as loud as anyone does, about 60 dB a metre away (ISO 9921): they are heard from as near as a singer's microphone.
	constexpr double WORDS_DISTANCE = 0.33; // m (estimate)
	constexpr double TYPICAL_FLOW = 2e-4; // m^3/s, a sung puff, for a body that is not a mouth

	// What leaks between the arytenoids: the air of the voice. Estimates; the first closes them. A woman's leak is no
	// smaller than a man's, though her folds are.
	constexpr double AIR_LEAK[] = {0.0, 2e-7, 5e-7, 1e-6, 1.8e-6, 3e-6}; // m^2
	constexpr const char *AIRS[] = {"Clean", "Hint of air", "Light air", "Airy", "Breathy", "Whispery"};
	constexpr int AIR_COUNT = sizeof(AIR_LEAK) / sizeof(*AIR_LEAK);
	// The size of the folds over the singer's own: from a woman's in a man's throat to half as large again. Smaller, a woman's or
	// a child's no longer start to beat; larger, a man's spend half a litre of air a second. How long a voice takes to
	// die away once the key is up; the least is about what folds take to part (Serry, Stepp & Peterson: 80 ms).
	constexpr const char *RING_ID = "voice_ring", *FOLDS_ID = "voice_folds", *FADE_ID = "voice_fade";
	constexpr double SMALLEST_FOLDS = 0.7, LARGEST_FOLDS = 1.5, FOLDS_SECONDS = 0.045; // x, x, time constant (estimate)
	constexpr double SHORTEST_FADE = 0.08, LONGEST_FADE = 3.0, USUAL_FADE = 0.12; // s
	// What the belly adds as a note begins, over the pressure the note asks for, and how long that takes to fall back. An accent
	// raises the pressure under the folds (Ladefoged, Three Areas of Experimental Phonetics, 1967); by how much here, and for how long, are estimates.
	constexpr const char *MOUTH_KEYS_ID = "voice_mouth_keys"; // the keys are a mouth, for whoever sings words
	constexpr const char *WORD_KEYS_ID = "voice_word_keys", *TIED_KEYS_ID = "voice_tied_keys", *REST_LINE_ID = "voice_rest_line"; // or they sing its song, a key, a syllable
	constexpr const char *BELLY_ID = "voice_belly", *WHEEL_ID = "voice_wheel", *FEELING_ID = "voice_feeling", *PHRASING_ID = "voice_phrasing";
	constexpr const char *SLIDE_ID = "voice_slide", *SCOOP_ID = "voice_scoop", *VIBRATO_ID = "voice_vibrato"; // the line of whoever sings words
	// How words are said: see SpeechManner.
	constexpr const char *ARTICULATION_ID = "voice_articulation", *PUSH_ID = "voice_push", *RELEASED_ID = "voice_released", *SIDES_ID = "voice_sides", *ENDINGS_ID = "voice_endings",
		*TEETH_ID = "voice_teeth", *TREMBLE_ID = "voice_tremble", *WEIGHT_ID = "voice_weight",
		*ROOM_ID = "voice_room", *BLEND_ID = "voice_blend", *QUICK_ID = "voice_quick", *TIP_ID = "voice_tip", *GROOVE_ID = "voice_groove", *MURMUR_ID = "voice_murmur",
		*STRIKE_ID = "voice_strike", *READY_ID = "voice_ready", *SEAL_ID = "voice_seal";
	// What that voice is made of: see VoiceFlesh.
	constexpr const char *LARYNX_ID = "voice_larynx_width", *THROAT_WIDTH_ID = "voice_throat_width", *SOFTNESS_ID = "voice_softness", *CHEST_ID = "voice_chest", *PAIRS_ID = "voice_pairs",
		*SPREAD_ID = "voice_spread", *DENSITY_ID = "voice_density", *DAMPING_ID = "voice_damping", *HARDNESS_ID = "voice_hard_edges";
	constexpr double HEAVIEST = 0.7; // octaves, of the depth of their soft layers, from the folds of a singer to the heaviest, or the lightest (estimate)
	constexpr double WIDEST_SCOOP = 200.0, WIDEST_VIBRATO = 100.0; // cents
	constexpr double BELLY_PUSH = 1.0, BELLY_SECONDS = 0.18; // times that pressure, time constant
	enum Wheel { WheelVibrato, WheelBreath, WheelFeeling };
	constexpr const char *WHEELS[] = {"Pitch vibrato", "Breath", "Calm to growl"};
	// Continuous: between two integers the tongue sits between two partials, as when a singer glides.
	constexpr double FIRST_PARTIAL = 4.0;
	constexpr double LAST_PARTIAL = 16.0;
	constexpr double DEFAULT_PARTIAL = 10.0;
}
