// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/JingleId.hpp"
#include "models/JingleSet.hpp"

// Sleigh bells and tambourine: the resonances, gains and random variation of the Synthesis ToolKit (Cook and Scavone,
// STK, Shakers.cpp: sleigh bells 2500, 5300, 6500, 8300, 9800 Hz, varied by 3 % at each collision; tambourine jingles
// 5600 and 8100 Hz, varied by 5 %). Here the variation is that of the bells themselves: each collision rings one of
// them. A ring bends in its plane at m (m^2 - 1) / sqrt(m^2 + 1), m = 2, 3, 4 (Fletcher & Rossing, The Physics of
// Musical Instruments, ch. 2). Diameters give those frequencies through the bell's own law. Losses, forces, numbers of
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
		{"Frame drum rings", 8, 3.0e-5, 0.06, {1.0, 2.83, 5.42, 0.0}, {1.0, 0.7, 0.4, 0.0}, MATERIAL_STEEL, 0.029, 0.0005, 0.004, 16.0, 0.45},
	};
}
