// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/DrumHead.hpp"
#include "models/drums/DrumId.hpp"
#include "models/drums/DrumStroke.hpp"
#include "models/bodies/MaterialId.hpp"

// Hand drums. Measured: the loads and the bayan's ratios (Sathej & Adhikari, "The eigenspectra of Indian musical
// drums", arXiv:0809.1320, figs. 3-4, table II, after Banerjee & Nag), the djembe's sizes and frequencies (bass 65-80 Hz,
// tone 343-401 Hz, tonpalo 568 Hz, slap 812 Hz: spectra published with the Wikipedia article "Djembe"), the daf's
// frame (53-55 cm, "The structure of Kurdistan daf", harmonytalk.com). Its long ring is an estimate. Every value marked "estimate" is a player's or a maker's order of magnitude, to be heard, not a
// measurement: tensions follow from the pitch wanted, and so do the strokes' places, forces and dampings.
namespace instrument::drums
{
	constexpr const char *PARAMETER = "drum";
	constexpr const char *NAMES[DrumCount] = {"Free head (keys play notes)", "Zones (centre to rim)", "Tabla (dayan)", "Bayan",
											  "Djembe", "Darbouka", "Daf"};

	// Table II, the experimental column, from its lowest mode (0.54).
	constexpr double BAYAN_RATIOS[] = {1.0, 1.759, 1.852, 2.815, 2.852, 3.241, 3.815, 3.889, 4.296, 4.370};

	// Table I, the experimental column, from its lowest mode (1.03).
	constexpr double TABLA_RATIOS[] = {1.0, 1.942, 2.913, 2.913, 3.883, 3.883, 4.883, 4.893, 4.932};

	constexpr DrumHead HEADS[DrumCount] = {
		{"Free"},
		{"Zones"},
		// 5.5 in head (common size); tension for a first mode near middle C (estimate).
		{"Tabla", 2.57, 0.492, 0.091, TABLA_RATIOS, 9, false, 0.0, 0.0, 0.0, false, 0.14, 0.0004, 3600.0, 0.006, 0.1, 3.0, MATERIAL_GOATSKIN, 2.0},
		// 9 in head (common size); first mode near 90 Hz (estimate).
		{"Bayan", 2.57, 0.29, 0.091, BAYAN_RATIOS, 10, true, 0.0, 0.0, 0.0, false, 0.23, 0.0005, 1150.0, 0.014, 0.4, 1.0, MATERIAL_GOATSKIN, 1.0},
		// 31 cm playing surface; tension for the measured tone. Bowl and throat are a maker's order of magnitude; the whole
		// drum then rings at 78, 384, 563 and 754-813 Hz, where the four strokes were measured.
		{"Djembe", 1.0, 0.0, 0.091, nullptr, 0, false, 0.013, 85.0, 3.3, false, 0.31, 0.0006, 13500.0, 0.022, 0.2, 5.0, MATERIAL_GOATSKIN, 0.3},
		// 22 cm Mylar head on a goblet; bowl and throat are estimates.
		{"Darbouka", 1.0, 0.0, 0.091, nullptr, 0, false, 0.004, 125.0, 5.0, false, 0.22, 0.00025, 7000.0, 0.012, 0.15, 5.0, MATERIAL_MYLAR, 0.875},
		{"Daf", 1.0, 0.0, 0.091, nullptr, 0, false, 0.0, 0.0, 0.0, true, 0.53, 0.0004, 900.0, 0.007, 0.12, 1.2, MATERIAL_GOATSKIN, 0.5},
	};

	// Resting one finger on the head takes this much from the modes that move under it (1/s, estimate).
	constexpr double FINGER_DECAY = 260.0;
	constexpr double REST_SECONDS = 0.12; // a resting hand stays at least this long (estimate)
	// From the finger to the strike, around the head: the pairs of modes left turn with the finger (radians, estimate).
	constexpr double FINGER_ANGLE = 0.9;
	// An open back sends the opposite wave: at low frequencies a free disc is a dipole of this length, in radii (from the
	// force on an oscillating disc, 8/3 rho a^3: Morse & Ingard, ch. 7).
	constexpr double DIPOLE_LENGTH = 8.0 / (3.0 * 3.141592653589793);
	constexpr double PICKUP = 0.7; // from where a drum is heard: sine of the angle from its axis (45 degrees, a listener across)
	constexpr double NEUTRAL = 0.5;		 // of the Strike Point and Hardness knobs: the strokes as written
	constexpr double BEND_SETTLED = 6.0; // time constants after which a bend has arrived

	// One stroke per key of the octave, C first: the seven white keys, and the black ones between. The same keys in
	// every octave. {name, force, position, hardness, hand, resting finger, palm, bend, seconds}; all estimates (the hands: HandConstants).
	constexpr int STROKES = 12;
	constexpr double MOST_PAD_FORCE = 2.0; // of the stroke's
	constexpr DrumStroke REST{"", 0.0};
	constexpr DrumStroke STROKE_TABLE[DrumCount][STROKES] = {
		{},
		{{"Centre", 1.0, 0.03, 0.4}, {"Centre, muted", 0.9, 0.03, 0.4, HandNone, -1.0, 90.0},
		 {"Near the centre", 1.0, 0.2, 0.5}, {"Near the centre, muted", 0.9, 0.2, 0.5, HandNone, -1.0, 90.0},
		 {"Middle", 1.0, 0.38, 0.55}, {"Off the middle", 1.0, 0.52, 0.6}, {"Off the middle, muted", 0.9, 0.52, 0.6, HandNone, -1.0, 90.0},
		 {"Outer", 1.0, 0.68, 0.7}, {"Outer, muted", 0.9, 0.68, 0.7, HandNone, -1.0, 90.0},
		 {"Edge", 1.0, 0.82, 0.8}, {"Edge, muted", 0.9, 0.82, 0.8, HandNone, -1.0, 90.0}, {"Rim", 1.0, 0.94, 0.95}},
		// Dayan. Na and Tin keep the ring finger on the head, which leaves the modes with a diameter.
		{REST, REST, {"Na", 1.4, 0.9, 0.7, HandTip, 0.35}, REST, {"Tin", 0.8, 0.62, 0.6, HandFinger, 0.35},
		 {"Tun", 0.9, 0.3, 0.5, HandFinger}, {"Te", 0.6, 0.15, 0.5, HandFingertips, -1.0, 170.0}, {"Ti", 0.7, 0.35, 0.6, HandFinger, -1.0, 210.0},
		 {"Tak", 1.2, 0.82, 0.6, HandFingertips, 0.2, 40.0}, {"Na (Dha)", 1.4, 0.9, 0.7, HandTip, 0.35}, {"Tin (Dhin)", 0.8, 0.62, 0.6, HandFinger, 0.35},
		 {"Tun (Dhun)", 0.9, 0.3, 0.5, HandFinger}},
		// Bayan. The heel of the hand presses the head after the stroke and raises it.
		{{"Ge", 1.0, 0.4, 0.3, HandFingers, -1.0, 0.0, 1.5, 0.12}, {"Ge, sliding up", 1.0, 0.4, 0.3, HandFingers, -1.0, 0.0, 7.0, 0.16}, REST,
		 {"Ke", 1.0, 0.3, 0.5, HandFingers, -1.0, 150.0}, REST, REST, REST, REST, {"Ge, sliding down", 1.0, 0.4, 0.3, HandFingers, -1.0, 0.0, -5.0, 0.2},
		 {"Ge (Dha)", 1.0, 0.4, 0.3, HandFingers, -1.0, 0.0, 1.5, 0.12}, {"Ge (Dhin)", 0.9, 0.4, 0.3, HandFingers, -1.0, 0.0, 2.5, 0.12},
		 {"Ge (Dhun)", 1.0, 0.35, 0.3, HandFingers, -1.0, 0.0, 4.0, 0.2}},
		// Djembe. The hand lies across the rim: flat fingers 8 cm long are centred 4 cm inside it, the tips of a slap less.
		{{"Bass", 0.85, 0.24, 0.5, HandPalm}, {"Bass, other hand", 0.72, 0.27, 0.5, HandPalm}, {"Tone", 1.2, 0.74, 0.5, HandFingers}, {"Tone, other hand", 1.05, 0.75, 0.5, HandFingers},
		 {"Slap", 2.0, 0.9, 0.95, HandFingertips, 0.1}, {"Muted tone", 1.0, 0.74, 0.5, HandFingers, -1.0, 110.0}, {"Slap, other hand", 1.8, 0.905, 0.95, HandFingertips, 0.1},
		 {"Closed slap", 1.6, 0.9, 0.95, HandFingertips, -1.0, 130.0}, {"Closed slap, other hand", 1.4, 0.905, 0.95, HandFingertips, -1.0, 130.0},
		 {"Tonpalo", 1.4, 0.64, 0.6, HandFingertips, 0.02}, {"Muted bass", 0.8, 0.24, 0.5, HandPalm, -1.0, 60.0}, {"Finger", 0.9, 0.8, 0.6, HandFinger}},
		{{"Doum", 1.3, 0.3, 0.5, HandJoints}, {"Doum, muted", 1.0, 0.3, 0.5, HandJoints, -1.0, 70.0}, {"Tek", 1.4, 0.88, 0.7, HandTip}, {"Tek, light", 0.9, 0.86, 0.7, HandTip},
		 {"Ka", 1.3, 0.865, 0.7, HandTip}, {"Sak", 0.8, 0.65, 0.5, HandFingers, -1.0, 150.0}, {"Ka, light", 0.8, 0.85, 0.7, HandTip},
		 {"Pa", 1.0, 0.7, 0.5, HandFingertips, -1.0, 90.0}, {"Finger roll", 0.7, 0.86, 0.7, HandTip}, {"Snap", 1.0, 0.8, 0.95, HandTip, 0.1},
		 {"Finger roll, other hand", 0.65, 0.85, 0.7, HandTip}, {"Rim", 1.6, 0.92, 0.95, HandTip}},
		{{"Doum", 1.15, 0.3, 0.5, HandJoints}, {"Doum, muted", 1.0, 0.3, 0.5, HandJoints, -1.0, 60.0}, {"Tek", 1.2, 0.86, 0.5, HandFingertips}, {"Tek, light", 0.8, 0.87, 0.5, HandFingertips},
		 {"Ka", 1.0, 0.84, 0.5, HandFingertips}, {"Pa", 0.8, 0.45, 0.5, HandFingers, -1.0, 110.0}, {"Ka, light", 0.7, 0.86, 0.5, HandFingertips}, {"Rings", 0.3, 0.9, 0.3, HandFingers},
		 {"Finger roll", 0.8, 0.9, 0.5, HandTip}, {"Doum, sliding", 1.0, 0.3, 0.5, HandFingers, -1.0, 0.0, 3.0, 0.15}, {"Finger roll, other hand", 0.7, 0.89, 0.5, HandTip},
		 {"Snap", 0.8, 0.92, 0.7, HandTip}},
	};
	// The same strokes in four letters: a dot is muted, a prime the other hand, a plus or a minus the way it slides. No two
	// different strokes of a drum are written alike.
	constexpr const char *BRIEFS[DrumCount][STROKES] = {
		{"", "", "", "", "", "", "", "", "", "", "", ""},
		{"Cen", "Cen.", "Nea", "Nea.", "Mid", "Off", "Off.", "Out", "Out.", "Edg", "Edg.", "Rim"},
		{"", "", "Na", "", "Tin", "Tun", "Te", "Ti", "Tak", "Na", "Tin", "Tun"},
		{"Ge", "Ge+", "", "Ke", "", "", "", "", "Ge-", "Ge", "Ge", "Ge"},
		{"Bass", "Bas'", "Tone", "Ton'", "Slap", "Ton.", "Sla'", "Clo", "Clo'", "Palo", "Bas.", "Fing"},
		{"Doum", "Dou.", "Tek", "tek", "Ka", "Sak", "ka", "Pa", "Roll", "Snap", "Rol'", "Rim"},
		{"Doum", "Dou.", "Tek", "tek", "Ka", "Pa", "ka", "Ring", "Roll", "Dou+", "Rol'", "Snap"},
	};
	// The stroke a drum plays when its keys play notes (keytrack on).
	constexpr int OPEN_STROKE[DrumCount] = {0, 0, 5, 0, 2, 2, 0};
}
