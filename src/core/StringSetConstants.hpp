// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/StringSet.hpp"
#include "core/CoreConstants.hpp"

namespace instrument::courses
{
	constexpr const char *NAMES[StringSetCount]{
		"Standard / Piano", "Classical guitar", "Violin", "Wire harp", "Sitar", "Tanpura"};
	constexpr int GUITAR_COUNT = 6, VIOLIN_COUNT = 4, SITAR_COUNT = 4;
	constexpr double POUND_FORCE = 4.4482216152605, KILOGRAM_FORCE = 9.80665;
	constexpr double MM = 1.0e-3;
	// D'Addario EJ45C tensions, bass first. Reference scale after Woodhouse.
	constexpr double GUITAR_LENGTH = 0.65;
	constexpr int GUITAR_KEYS[GUITAR_COUNT]{40, 45, 50, 55, 59, 64};
	constexpr double GUITAR_LBF[GUITAR_COUNT]{15.3, 14.7, 13.6, 12.3, 12.0, 16.2};
	// Larsen Original Medium, aluminium D, steel E, standard A.
	constexpr double VIOLIN_LENGTH = 0.325;
	constexpr int VIOLIN_KEYS[VIOLIN_COUNT]{55, 62, 69, 76};
	constexpr double VIOLIN_KGF[VIOLIN_COUNT]{4.5, 4.2, 5.7, 7.3};
	// Sitar Factory wire gauges, Vyasarayani et al. speaking length.
	// Kharaj pancham melody strings only, Sa at D4 (MIDI 62).
	constexpr double SITAR_LENGTH = 0.910;
	constexpr int SITAR_KEYS[SITAR_COUNT]{38, 45, 50, 55};
	constexpr double SITAR_GAUGE_MM[SITAR_COUNT]{0.71, 0.56, 0.41, 0.30};
	// Pyramid 706/4 gauges, Toss Levy male scale, low Sa / Pa / Sa / Sa, bass first.
	constexpr int TANPURA_COUNT = AUTO_WIRES;
	// Clayton, Table 4, Tanpura R. Inter-onset intervals in seconds, independent of tempo.
	constexpr double TANPURA_GAPS[]{0.77, 0.66, 0.61, 0.96};
	constexpr int TANPURA_ORDER[]{1, 2, 3, 0};
	constexpr float TANPURA_TOUCH = 84.f / 127.f; // listening reference, not a measured force
	constexpr double TANPURA_LENGTH = 1.010;
	constexpr int TANPURA_KEYS[TANPURA_COUNT]{36, 43, 48, 48};
	constexpr double TANPURA_GAUGE_MM[TANPURA_COUNT]{0.70, 0.55, 0.50, 0.50};
	constexpr bool openLayout(StringSet set) { return set == WireHarp || set == Tanpura; }
	// Simon Chadwick, Rev. Best harp, 2019, length accuracy +/- 5 mm.
	// Bass first. The two unison pins are distinct. See docs/STR-11A.md.
	constexpr int HARP_COUNT = 35;
	constexpr double HARP_HZ[HARP_COUNT]{
		46, 52, 58, 63, 69, 78, 86, 92, 104, 115, 127, 138, 156, 173, 184, 184,
		208, 231, 254, 277, 311, 346, 369, 415, 461, 507, 553, 623, 692, 738,
		830, 922, 1014, 1107, 1245};
	constexpr double HARP_LENGTH_MM[HARP_COUNT]{
		925, 890, 855, 820, 780, 740, 705, 660, 620, 580, 550, 515, 480, 455, 425, 400,
		375, 350, 320, 305, 285, 260, 245, 230, 215, 200, 190, 185, 175, 165, 160, 145, 125, 110, 90};
	constexpr double harpGaugeMm(int i)
	{
		return i < 6 ? 1.2 : i < 19 ? 0.9 : i < 30 ? 0.7 : 0.75;
	}
}
