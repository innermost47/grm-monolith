// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/strings/PluckConstants.hpp"
#include "models/bodies/BodyKind.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/strings/StringInstrument.hpp"
#include "models/strings/StringSet.hpp"
#include "models/piano/WireScale.hpp"

namespace instrument::courses
{
	constexpr const char *NAMES[StringSetCount]{
		"Standard", "Classical guitar", "Violin", "Wire harp", "Sitar", "Tanpura", "Guzheng", "Sarod", "Piano"};
	// How each is played. Guitar: the sound hole ends a fifth of the string away from the bridge, and the hand stays between
	// both. Sitar: the hand rests where the neck meets the gourd, 19 to 21 cm from the bridge on the drawings of Klaas Janssens,
	// and the finger plucks a little nearer: 0.17 is an estimate, like the bow of the violin (3 cm) and the place of the harp,
	// under the middle. Tanpura: Woodhouse, Euphonics 12.3. Guzheng: a seventh of the string (Zhang et al.). Sarod: by ear.
	// The melody of a sitar stays on its main string once the low keys pluck its open ones. That of a sarod keeps its four
	// strings beside the rhythm, and leaves the lowest one to the sympathetic strings, whose keys go up to it.
	constexpr StringInstrument INSTRUMENTS[StringSetCount]{
		{BodyNone, MATERIAL_STEEL, ExciterPluck, pluck::Classic, DEFAULT_STRIKE_POSITION, Voicing::Poly, Neck::Frets, 0, {0, 0}},
		{BodyGuitar, MATERIAL_NYLON, ExciterPluck, pluck::Nail, 0.20, Voicing::Poly, Neck::Frets, 0, {0, 0}},
		{BodyNone, MATERIAL_STEEL, ExciterBow, pluck::Classic, 0.09, Voicing::Poly, Neck::Smooth, 0, {0, 0}},
		{BodyNone, MATERIAL_BRASS, ExciterPluck, pluck::Nail, 0.40, Voicing::PerWire, Neck::Open, 0, {0, 0}},
		{BodySitar, MATERIAL_STEEL, ExciterPluck, pluck::Mizrab, 0.17, Voicing::MonoLegato, Neck::HighFrets, 62, {3, 3}},
		{BodyTanpura, MATERIAL_STEEL, ExciterPluck, pluck::Pad, 0.30, Voicing::PerWire, Neck::Open, 0, {0, 0}},
		{BodyGuzheng, MATERIAL_STEEL, ExciterPluck, pluck::Nylon, 0.143, Voicing::PerWire, Neck::Pressed, 0, {0, 0}},
		{BodySarod, MATERIAL_STEEL, ExciterPluck, pluck::Coconut, 0.12, Voicing::WireLegato, Neck::Smooth, 60, {0, 1}},
		{BodyNone, MATERIAL_STEEL, ExciterStrike, pluck::Classic, DEFAULT_STRIKE_POSITION, Voicing::Poly, Neck::Open, 0, {0, 0}}}; // on its own table
	// A string set whose wires StringSetSolver lays one by one. Those of a piano follow their own scale (PianoScaleSolver), as far
	// as its knob says: picked by their name, or under any stroke for the sounds saved before they had one.
	constexpr bool isLaid(int set) { return set != GenericStrings && set != PianoStrings; }
	constexpr bool isPiano(int set, int exciter, double knob) { return knob > 0.0 && (set == PianoStrings || exciter == ExciterStrike); }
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
	// The cycle can be played otherwise: the wait after each string, and its force.
	constexpr const char *TANPURA_GAP_ID = "tanpura_gap", *TANPURA_TOUCH_ID = "tanpura_touch"; // then 1 to 4, in the order they are plucked
	constexpr double TANPURA_LEAST_GAP = 0.1, TANPURA_MOST_GAP = 4.0; // s
	constexpr double TANPURA_LENGTH = 1.010;
	constexpr int TANPURA_KEYS[TANPURA_COUNT]{36, 43, 48, 48};
	constexpr double TANPURA_GAUGE_MM[TANPURA_COUNT]{0.70, 0.55, 0.50, 0.50};
	// Sarod in the style of Ali Akbar Khan, Sa at C4: lower Sa, Pa, Sa, Ma, bass first. Gauges of the Pyramid set
	// (India Instruments): 0.41 and 0.25 mm bronze, 0.23 and 0.20 mm steel. Speaking length near 700 mm (Raga
	// Junglism). The strings are stopped by the nail on a steel fingerboard without frets.
	constexpr int SAROD_COUNT = 4;
	constexpr double SAROD_LENGTH = 0.700;
	constexpr int SAROD_KEYS[SAROD_COUNT]{48, 55, 60, 65};
	constexpr double SAROD_GAUGE_MM[SAROD_COUNT]{0.41, 0.25, 0.23, 0.20};
	// The matter of every string, MaterialId, or as the instrument is built with them. A menu starts with that one; sounds
	// saved before it say another matter with the material of the module.
	constexpr const char *MATTER_ID = "string_matter", *AS_BUILT_NAME = "Strings as built";
	constexpr int AS_BUILT = -1;
	constexpr int matterOf(StringSet set, int choice, int material)
	{
		return set == GenericStrings ? AS_BUILT : choice > 0 ? choice - 1 : set != PianoStrings && material != INSTRUMENTS[set].material ? material : AS_BUILT;
	}
	constexpr Neck neckOf(StringSet set) { return INSTRUMENTS[set].neck; }
	// Instruments with chikari, the open drone strings of the rhythm, and with sympathetic strings.
	constexpr bool hasChikari(StringSet set) { return INSTRUMENTS[set].sa > 0; }
	// One melody over the length of each string: two keys that fall on the same one cannot sound together. (A guitarist would take
	// the second note on another string, which the fixed places of the keys do not do yet.)
	constexpr bool oneNoteAString(StringSet set) { return hasChikari(set); }
	constexpr bool openLayout(StringSet set) { return neckOf(set) == Neck::Open || neckOf(set) == Neck::Pressed; }
	// A pressed layout plays the notes between its strings by raising the lower one, as the left hand does.
	constexpr bool pressedLayout(StringSet set) { return neckOf(set) == Neck::Pressed; }
	constexpr bool pulledLayout(StringSet set) { return neckOf(set) == Neck::HighFrets; }

	// Guzheng of 21 strings in D pentatonic, bass first (Acoustics of the Guzheng, BioResources, 73.41 to 1174.7 Hz).
	// Lowest string 950 mm at 0.02057 kg/m and 400 N (Zhang et al., arXiv:1910.05447); the highest speaks over about
	// 160 mm (thesis "Extending the sound of the guzheng", White Rose 8788). Lengths between follow one power law
	// (estimate). Overall diameters: Thomann steel set, whose list repeats one value too many, 0.63.
	constexpr int GUZHENG_COUNT = 21;
	constexpr int GUZHENG_KEYS[GUZHENG_COUNT]{38, 40, 42, 45, 47, 50, 52, 54, 57, 59, 62, 64, 66, 69, 71, 74, 76, 78, 81, 83, 86};
	constexpr double GUZHENG_GAUGE_MM[GUZHENG_COUNT]{2.11, 1.98, 1.84, 1.65, 1.55, 1.43, 1.34, 1.26, 1.21, 1.10, 0.96,
		0.92, 0.84, 0.80, 0.70, 0.70, 0.75, 0.63, 0.54, 0.52, 0.51};
	constexpr double GUZHENG_LONGEST = 0.950, GUZHENG_SHORTEST = 0.160;
	constexpr double GUZHENG_LINEAR_DENSITY = 0.02057;
	// Steel under the winding and the nylon: 0.6 mm in the lowest string (Zhang et al.), 0.35 mm at the top (estimate).
	constexpr double GUZHENG_CORE_MM[2]{0.60, 0.35};
	// Between the fixed bridges: 51.5 in at the bass, 41 in at the treble (a player's tape measure).
	constexpr double GUZHENG_RAIL[2]{1.308, 1.041};
	constexpr double guzhengRail(double length)
	{
		return GUZHENG_RAIL[1] + (GUZHENG_RAIL[0] - GUZHENG_RAIL[1]) * (length - GUZHENG_SHORTEST) / (GUZHENG_LONGEST - GUZHENG_SHORTEST);
	}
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

	// The open strings a melody instrument can carry beside its own are as long as its highest string. The others borrow the
	// sitar's.
	constexpr WireScale openScale(StringSet set)
	{
		switch (set)
		{
		case ClassicalGuitar: return {GUITAR_LENGTH, GUITAR_KEYS[GUITAR_COUNT - 1]};
		case Violin: return {VIOLIN_LENGTH, VIOLIN_KEYS[VIOLIN_COUNT - 1]};
		case Sarod: return {SAROD_LENGTH, SAROD_KEYS[SAROD_COUNT - 1]};
		default: return {SITAR_LENGTH, SITAR_KEYS[SITAR_COUNT - 1]};
		}
	}
}
