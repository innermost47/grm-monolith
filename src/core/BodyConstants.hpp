// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/TableWoods.h"
#include "models/BodyKind.hpp"
#include "models/BodyShape.hpp"

// The bodies of the string instruments. Sources, units and estimates: docs/STRING-BODIES.md.
namespace instrument::body
{
	constexpr const char *PREFIX = "body_"; // of the knobs below
	constexpr const char *KIND_ID = "body_kind", *WOOD_ID = "body_wood", *WIDTH_ID = "body_width", *THICKNESS_ID = "body_thickness",
						 *ARCH_ID = "body_arch", *TENSION_ID = "body_tension", *DEPTH_ID = "body_depth", *HOLE_ID = "body_hole",
						 *SEAT_ID = "body_seat", *BRIDGE_ID = "body_bridge", *LISTEN_ID = "body_listen";

	// Knob ranges, in the units shown.
	constexpr float MIN_WIDTH_CM = 12.0f, MAX_WIDTH_CM = 80.0f;
	constexpr float MIN_THICKNESS_MM = 0.2f, MAX_THICKNESS_MM = 14.0f;
	constexpr float MAX_ARCH_MM = 45.0f;
	constexpr float MIN_TENSION = 500.0f, MAX_TENSION = 8000.0f; // N/m
	constexpr float MIN_DEPTH_CM = 3.0f, MAX_DEPTH_CM = 50.0f;
	constexpr float MAX_HOLE_CM = 6.0f; // radius
	constexpr double WIDEST_HOLE = 0.4; // of half the free table: a sound hole never cuts it in two
	constexpr float MIN_BRIDGE_MM = 2.0f, MAX_BRIDGE_MM = 40.0f;

	// Damping ratio of the lowest modes of a setar's assembled table, 0.010 (walnut) to 0.012 (mulberry): Pedrammehr et al.,
	// Journal of Vibroengineering 20(7), 2018. 1/Q is twice that. The same for every wood, for want of measurements.
	constexpr double WOOD_LOSS = 0.022;
	constexpr double SKIN_LOSS = 0.040; // estimate: a dry goatskin, of the order of the drum heads' losses

	// What a gourd 7 mm thick opposes to the turning of its rim, 2 beta D with beta^4 = 3 (1 - nu^2) / (R h)^2 (long thin shell,
	// Timoshenko), for a modulus of 1 GPa: an estimate, nobody has published the stiffness of a dried gourd.
	constexpr double GOURD_WALL = 2000.0; // N

	// Bone along its length: the middle of 15 to 24 GPa (bovine, Abdel-Wahab, Alam and Silberschmidt, Journal of the Mechanical
	// Behavior of Biomedical Materials 4(5), 2011), 1990 kg/m3. They measure a loss factor of 0.035 to 0.1 on fresh bone; that of
	// a dried and polished bridge, with its joints, is an estimate.
	constexpr double BONE_DENSITY = 1990.0, BONE_YOUNG = 19.5e9, BONE_LOSS = 0.02;
	// East Indian rosewood, The Wood Database.
	constexpr double ROSEWOOD_DENSITY = 855.0, ROSEWOOD_YOUNG = 12.3e9;

	// Bridges. Sitar: the three drawn with their tabli by Klaas Janssens, 6.8 to 8.3 cm wide, feet 0.65 to 0.9 cm wide and 2.5 to
	// 3.4 cm long, 12 to 14 cm above the lower rim, that is in the middle of the free table. Every thickness is an estimate, as
	// are the bridges of the others: a tanpura's is a larger table of bone, a sarod's a thin blade standing on the skin, a
	// guitar's is glued all along, a guzheng has one block for each string.
	//                                    width  foot   feet    seat   lean hollow legs   density            Young           loss       thickness
	constexpr BridgeShape SITAR_BRIDGE{0.0767, 0.029, 0.0685, 0.004, 0.5, true, 0.004, BONE_DENSITY, BONE_YOUNG, BONE_LOSS, 0.007};
	constexpr BridgeShape TANPURA_BRIDGE{0.075, 0.035, 0.065, 0.004, 0.3, true, 0.005, BONE_DENSITY, BONE_YOUNG, BONE_LOSS, 0.008};
	constexpr BridgeShape SAROD_BRIDGE{0.055, 0.005, 0.045, -0.010, 0.3, true, 0.001, BONE_DENSITY, BONE_YOUNG, BONE_LOSS, 0.020};
	constexpr BridgeShape GUITAR_BRIDGE{0.190, 0.028, 0.110, -0.010, 0.3, false, 0.0, ROSEWOOD_DENSITY, ROSEWOOD_YOUNG, WOOD_LOSS, 0.0045};
	constexpr BridgeShape GUZHENG_BRIDGE{0.030, 0.010, 0.020, 0.0, 0.0, false, 0.0, ROSEWOOD_DENSITY, ROSEWOOD_YOUNG, WOOD_LOSS, 0.035};

	// Its ribs: the same relation for 2 mm of rosewood bent across its grain. Its braces: what brings its two lowest modes
	// between the two published pairs, 96 and 196 Hz (University of New South Wales), 102 and 214 Hz (Christensen & Vistisen).
	constexpr double GUITAR_WALL = 100.0, GUITAR_BRACES = 6.0, GUZHENG_WALL = 5000.0;

	// Tables. Sitar: nine tablis measured by Klaas Janssens (Sitar Factory, "Tabli info"): 33 to 34.7 cm wide, domed by 22.5 to
	// 26.5 mm, 5 to 10 mm thick, glued on 1 to 1.5 cm. Tanpura: Toss Levy, male, tabli 37 to 45 cm, gourd 137 cm round; thickness
	// and dome borrowed from the sitar's. Sarod: 25 cm wide (Metropolitan Museum 500717), its skin's tension estimated. Guitar:
	// usual sizes of a classical guitar. Guzheng: 163 x 34 cm, table 8 mm, both long walls holding it firmly (estimates).
	constexpr BodyShape SHAPES[BodyKindCount] = {
		{"No body", 1.0, 0.0, 0.0, 1.0, false, false, 0.0, {}, TableWoods::Tun, 0.34, 0.007, 0.025, 2500.0, 0.22, 0.0},
		{"Sitar body", 0.79, 0.0125, GOURD_WALL, 1.0, false, false, 0.67, SITAR_BRIDGE, TableWoods::Tun, 0.34, 0.007, 0.025, 2500.0, 0.22, 0.0},
		{"Tanpura body", 0.79, 0.0125, GOURD_WALL, 1.0, false, false, 0.67, TANPURA_BRIDGE, TableWoods::Tun, 0.41, 0.007, 0.028, 2500.0, 0.30, 0.0},
		{"Sarod body", 0.95, 0.005, 0.0, 1.0, false, true, 0.67, SAROD_BRIDGE, TableWoods::Goatskin, 0.25, 0.0004, 0.0, 2500.0, 0.17, 0.0},
		{"Guitar body", 0.80, 0.006, GUITAR_WALL, GUITAR_BRACES, false, false, 1.86, GUITAR_BRIDGE, TableWoods::Spruce, 0.365, 0.0025, 0.002, 2500.0, 0.095, 0.0425},
		{"Guzheng body", 4.60, 0.010, GUZHENG_WALL, 1.0, true, false, 0.90, GUZHENG_BRIDGE, TableWoods::Paulownia, 0.34, 0.008, 0.030, 2500.0, 0.09, 0.040},
	};
	constexpr bool known(int kind) { return kind > BodyNone && kind < BodyKindCount; }

	// Where the listener stands: 1 m away, off the axis of the table and off its two axes of symmetry, so that every mode is
	// heard as it would be by somebody sitting in front of the player.
	constexpr double LISTENING_DISTANCE = 1.0, LISTENING_TILT = 0.52, LISTENING_TURN = 0.79; // m, rad, rad
	// The microphone there is at full scale for 1 Pa (94 dB), the level sound level calibrators work at.
	constexpr double MICROPHONE_FULL_SCALE = 1.0; // Pa
	// From there to the level of the modules, before the master's headroom.
	inline const double MICROPHONE_GAIN = std::pow(10.0, -MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE) / MICROPHONE_FULL_SCALE;

	constexpr double HIGHEST_HZ = 16000.0; // modes above it are left out
	constexpr double STRING_BAND_HZ = 14000.0; // of a string on a jawari
	// The curve of a jawari shrinks with the string that a finger shortens, so it takes as many modes to follow at every parda.
	// The finest of them only meet the curve: nobody hears them. See docs/STRING-BODIES.md for what fewer would lose.
	constexpr int WRAP_MODES = 53;
	constexpr int MAX_WRAP_STEPS = 4; // of the string in a sample, to carry them
	constexpr double DEAF_PORT = 1e-4;	   // kg^(-1/2): under it the bridge does not move a mode
}
