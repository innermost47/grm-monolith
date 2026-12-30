// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/JingleId.hpp"
#include "models/drums/JingleSet.hpp"

// Sleigh bells and tambourine: the resonances, gains and random variation of the Synthesis ToolKit (Cook and Scavone,
// STK, Shakers.cpp: sleigh bells 2500, 5300, 6500, 8300, 9800 Hz, varied by 3 % at each collision; tambourine jingles
// 5600 and 8100 Hz, varied by 5 %). Here the variation is that of the bells themselves: each collision rings one of
// them. The rings of a daf are iron wire 1 mm thick, bent to 15-18 mm and hung by fours ("The structure of Kurdistan
// daf", harmonytalk.com, parts VI-VII): in its plane such a ring bends first at 0.427 sqrt(E / rho) (d / 4) / R^2
// = 7.9 kHz for the mean one, 18 % either way, out of it 3 % lower (Fletcher & Rossing, The Physics of Musical
// Instruments, ch. 2); its next modes are above 20 kHz. The Size knob starts at 2 cm:
// the thickness makes up for it. The chain's own contacts stop it early. Diameters give those frequencies through the bell's own law. Losses, forces, numbers of
// grains and the ghungroo's spread are estimates; a ghungroo's bells are smaller, so higher.
namespace instrument::jingles
{
	constexpr const char *PARAMETER = "jingles";
	constexpr const char *NAMES[JingleCount] = {"One bell", "Sleigh bells", "Ghungroo (ankle bells)", "Tambourine jingles", "Frame drum rings"};
	constexpr JingleSet SETS[JingleCount] = {
		{"One bell"},
		{"Sleigh bells", 6, 3.0e-5, 0.03, {1.0, 2.12, 2.6, 3.32, 3.92}, {1.0, 1.0, 1.0, 0.5, 0.3}, MATERIAL_BRASS, 0.0271, 0.0005, 0.0022, 16.0, 0.36},
		{"Ghungroo", 6, 3.0e-5, 0.09, {1.0, 2.12, 2.6, 3.32, 3.92}, {1.0, 1.0, 0.8, 0.4, 0.2}, MATERIAL_BRASS, 0.0225, 0.0005, 0.0035, 18.0, 0.55},
		{"Tambourine jingles", 8, 3.0e-5, 0.05, {1.0, 1.446, 0.0}, {0.8, 1.0, 0.0}, MATERIAL_BRASS, 0.0181, 0.0005, 0.0045, 13.0, 0.42},
		{"Frame drum rings", 24, 3.0e-5, 0.18, {1.0, 0.97, 0.0}, {3.0, 2.4, 0.0}, MATERIAL_STEEL, 0.02, 0.000623, 0.009, 16.0, 0.62, true},
	};
}
