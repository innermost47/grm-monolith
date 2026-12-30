// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument::tarab
{
	// Ashwin Batish, Sitar Lesson 4. Use the eleven-wire KKSongs
	// tuning as a starting point, with room for two additional wires.
	constexpr int CAPACITY = 13;
	constexpr int FIRST_KEY = 42; // F#1, immediately above the Chikari controls
	constexpr const char *PLAY_ID = "tarab_play";
	// Spare keys around the Chikari controls. Freire et al., table 6, guitar proxy.
	constexpr int FORWARD_KEY = 39, BACKWARD_KEY = 35;
	constexpr auto SWEEP_ID = "tarab_sweep", AUTO_ID = "tarab_auto", GAP_ID = "tarab_gap_ms";
	constexpr float MIN_GAP_MS = 5.f, DEFAULT_GAP_MS = 16.f, MAX_GAP_MS = 40.f;
	constexpr int DEFAULT_SA = 62; // D, as for the STR-11A melody strings
	constexpr int AUTOMATIC = 0, MUTED = 1, FIRST_PIN = 2;
	constexpr const char *ENABLE_ID = "tarab_enabled";
	constexpr const char *SOLO_ID = "tarab_solo";
	constexpr const char *LEVEL_ID = "tarab_level";
	// Symmetric monitor range, covering the 40.7 dB RMS offset measured
	// with La Valse. Unity at centre, mute at the bottom. No mechanical gain.
	constexpr float PICKUP_LIMIT_DB = 48.0f;
	constexpr const char *RAGA_ID = "tarab_raga";
	constexpr const char *TONIC_ID = "tarab_tonic";
	constexpr const char *WIRE_PREFIX = "tarab_wire_";
	constexpr const char *SWARA[12]{
		"Sa", "Komal Re", "Re", "Komal Ga", "Ga", "Ma",
		"Tivra Ma", "Pa", "Komal Dha", "Dha", "Komal Ni", "Ni"};
	constexpr const char *SOLFEGE[12]{
		"Do", "Do#", u8"R\u00e9", u8"R\u00e9#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};

	// George Howlett's Hindustani Raga Index. See docs/SYM-RAGA.md
	// for the distinction between tuning sets and melodic grammar.
	constexpr const char *RAGAS[]{
		"Yaman", "Bhairavi", "Bhimpalasi / Kafi / Bageshri", "Bhairav",
		"Malkauns", "Bhupali", "Bilawal", "Durga", "Darbari", "Todi", "Bihag", "Desh"};
	constexpr int RAGA_COUNT = sizeof(RAGAS) / sizeof(RAGAS[0]);
	// Slots Sa Re Ga Ma Pa Dha Ni, plus an optional second form.
	// Absent degrees double a neighbour according to the tuning guide.
	constexpr int DEGREES[][8]{
		{0, 2, 4, 6, 7, 9, 11, -1},
		{0, 1, 3, 5, 7, 8, 10, -1},
		{0, 2, 3, 5, 7, 9, 10, -1},
		{0, 1, 4, 5, 7, 8, 11, -1},
		{0, 0, 3, 5, 5, 8, 10, -1},
		{0, 2, 4, 4, 7, 9, 9, -1},
		{0, 2, 4, 5, 7, 9, 11, -1},
		{0, 2, 2, 5, 7, 9, 9, -1},
		{0, 2, 3, 5, 7, 8, 10, -1},
		{0, 1, 3, 6, 7, 8, 11, -1},
		{0, 2, 4, 5, 7, 9, 11, 6},
		{0, 2, 4, 5, 7, 9, 11, 10}};
	static_assert(sizeof(DEGREES) / sizeof(DEGREES[0]) == RAGA_COUNT);
	constexpr double GAUGE_MM = 0.23; // Sitar Factory TARAV, middle of three listed steel sizes
}
