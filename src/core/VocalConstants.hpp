// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Singer.hpp"

namespace instrument::vocal
{
	enum Style { Choir, Solo, Overtone, Legacy, StyleCount };
	constexpr const char *STYLE_ID = "voice_style";
	// The ventricular folds, above the vocal folds. Squeezed (khoomii): they close at the same rate in opposite
	// phase. Kargyraa: they close once every two periods, hence the octave below (Sakakibara et al., 144th ASA
	// meeting, 2002). No published figure was found for how far: the depths and the grain are estimates.
	enum Throat { ClearThroat, Squeezed, Kargyraa, ThroatCount };
	constexpr const char *THROAT_ID = "voice_throat";
	constexpr const char *THROATS[ThroatCount] = {"Clear throat", "Squeezed throat", "Kargyraa - octave below"};
	constexpr double THROAT_RELAXED = 0.2, THROAT_TIGHT = 0.95; // share of the flow they hold back, over the hardness
	constexpr double THROAT_GRAIN = 0.12;	// how much that share varies from one closure to the next
	// Sharpness of a closure against a plain cosine: squeezed, it splits each pulse; kargyraa hides one in two.
	constexpr double SQUEEZED_SHARPNESS = 20.0, KARGYRAA_SHARPNESS = 1.0;
	constexpr const char *SINGER_ID = "voice_singer";
	constexpr const char *SINGERS[SINGER_COUNT] = {"Man", "Woman", "Child"};
	// m, from the glottis to the lips. The man's is the reference of the formants below. A woman's: 14.1 cm
	// (Goldstein 1980). A child's: an estimate, from their third formants against a man's.
	constexpr double TRACT_LENGTHS[SINGER_COUNT] = {0.17, 0.141, 0.125};
	constexpr const char *AIR_ID = "voice_air";
	// A sound without this knob predates it, and its LFO targets with it.
	constexpr const char *HARMONIC_ID = "voice_overtone";
	constexpr const char *HARMONIC_NAME = "Harmonic";
	constexpr const char *STYLES[StyleCount] = {"Choir", "Solo", "Overtone", "Legacy (0.6.0)"};

	// Pitch of a singer. The drift is the flutter of Klatt & Klatt ("Analysis, synthesis, and perception of voice
	// quality variations among female and male talkers", JASA 87, 1990): three slow sines, here at their 25 % setting.
	constexpr double DRIFT_RATES_HZ[] = {12.7, 7.1, 4.7};
	constexpr double DRIFT_DEPTH = 0.25 / 50.0; // of the frequency, for each sine
	constexpr double DRIFT_SINGER_OFFSET = 3.7; // s, between two singers of a section
	// A solo vibrato is wider than that of a section, and comes once the note is settled. The depth, its onset, the
	// slide, the scoop and the shimmer are estimates.
	constexpr double SOLO_VIBRATO_CENTS = 45.0;
	constexpr double VIBRATO_DELAY_SECONDS = 0.35, VIBRATO_GROWTH_SECONDS = 0.6;
	constexpr double VIBRATO_RATE_SPREAD = 0.05; // from one singer of a section to the next
	constexpr double SLIDE_SECONDS = 0.045;		 // time constant, from one note to the next
	constexpr double SCOOP_CENTS = 70.0;		 // how far under the note a singer starts
	constexpr double SHIMMER = 0.04;			 // how much a pulse differs in strength from the next
	constexpr int PITCH_REFRESH_SAMPLES = 16;
	// The tract is driven by the flow: under this frequency the integrated source leaks away, above it lies the voice.
	constexpr double FLOW_LEAK_HZ = 15.0;
	constexpr double FLOW_REFERENCE_HZ = 500.0; // first formant of a neutral 17 cm tract, c / 4L

	// Source HNR design settings in dB. Index zero is exact silence of the
	// aspiration source. These are control steps, not clinical thresholds.
	constexpr int AIR_DB[] = {0, 40, 30, 20, 10, 0};
	constexpr int AIR_COUNT = sizeof(AIR_DB) / sizeof(*AIR_DB);
	// The harmonic knob is continuous: between two integers the focused
	// formant sits between partials, as when a singer glides.
	constexpr double FIRST_PARTIAL = 4.0;
	constexpr double LAST_PARTIAL = 16.0;
	constexpr double DEFAULT_PARTIAL = 10.0;
	// Bloothooft et al., ICPhS 1991, section 3.2. The low F2 width is
	// also used as a design target above the F2/F3 transition. See docs/V.md.
	constexpr double FOCUS_WIDTH_HZ = 40.0;
	constexpr double MERGE_HZ = 800.0;
}
