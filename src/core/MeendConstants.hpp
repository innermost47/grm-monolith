// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::meend
{
	// Meend: the player pulls a stopped sitar string sideways along the curved parda (fret). The wire lengthens,
	// its tension rises and the note bends up. Only an upward wheel pulls; a descending meend is pre-pulled.
	// See docs/SITAR-MEEND.md.

	// Parda length across the neck: replacement sets of 20 frets are sold at 90 to 98 mm (Vadyam, Terrapin
	// Trading). The string is pulled from the middle of the fret towards its end: half of the shorter length.
	constexpr double PARDA_LENGTH = 0.090;
	constexpr double PARDA_REACH = PARDA_LENGTH / 2.0;
	constexpr int PARDA_COUNT = 20;
	// A meend raises the main string by up to a fifth (Weisser & Demoucron, "Shaping the resonance. Sympathetic
	// strings in Hindustani classical instruments", POMA). The finger force that plays it at the easiest parda
	// of the main string bounds every other pull.
	constexpr double OBSERVED_RATIO = 1.5;
	// MIDI uses an equal-tempered fifth. Keep the 3:2 observation for force calibration only.
	constexpr double MAX_SEMITONES = 7.0;
	// A guzheng string is pressed up to a minor third beside its bridge (the usual teaching limit, estimate).
	constexpr double PRESS_SEMITONES = 3.0;
	constexpr double RATIO_TOLERANCE = 1e-8; // numerical tolerance for the GRM endpoint
	// MIDI grouping policy from the first onset, independent of pick hardness.
	constexpr double CHORD_WINDOW_SECONDS = 0.016;
	// The upward half of a 14-bit MIDI pitch wheel.
	constexpr int WHEEL_CENTRE = 8192;
	constexpr int WHEEL_TOP = 16383;

	// Chiruthapudi, ISMIR 2022, figs. 3 and 1. Approximate spans on the
	// published time axes, not population means. See docs/SITAR-MEEND.md.
	constexpr double UP_SECONDS = 3.502 * 100 / 2112;
	constexpr double DOWN_SECONDS = 3.912 * 85 / 2128;
	constexpr double UP_ARRIVAL = 3.502 * 180 / 2112;
	constexpr double DOWN_ARRIVAL = 3.912 * 195 / 2128;
	constexpr double REFERENCE_KEY = 60.0, WHOLE_TONE = 2.0;
	// User control range, independent of the mechanical limits.
	constexpr float MIN_MS = 1.f, MAX_MS = 2000.f, DEFAULT_MS = 160.f;
	constexpr auto AUTO_ID = "meend_auto", TIME_ID = "meend_ms";
}
