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
	// The upward half of a 14-bit MIDI pitch wheel.
	constexpr int WHEEL_CENTRE = 8192;
	constexpr int WHEEL_TOP = 16383;
}
