// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Singer.hpp"

namespace instrument::vocal
{
	enum Style { Choir, Solo, Overtone, Legacy, StyleCount };
	constexpr const char *STYLE_ID = "voice_style";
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
