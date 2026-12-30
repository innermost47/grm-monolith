// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::board
{
	// Ege & Boutillon, ISMA 2010, pp. 5–7. SI except frequencies in Hz.
	constexpr double LENGTH = 1.39, WIDTH = 0.91, MASS = 9.0;
	constexpr double MODAL_SPACING = 19.5, LOSS_FACTOR = 0.02;
	constexpr double BRIDGE_X = 4.0 / 5.0, BRIDGE_Y = 5.0 / 6.0;
	constexpr double TRANSITION_HZ = 1100.0, LIMIT_HZ = 2500.0;
	constexpr double RIB_SPACING = 0.128, BAY_LENGTH = 0.55, THICKNESS = 0.008;
	// Boutillon & Ege, JSV 332 (2013), table 1, Sitka spruce.
	constexpr double ALONG = 11.5e9, ACROSS = 0.47e9, SHEAR = 0.5e9;
	constexpr double POISSON = 0.3, DENSITY = 392.0;
	// Meyer, Acoustics and the Performance of Music, sec. 4.5.
	constexpr double CLOSED_LOSS_DB = 10.0, PLAYER_BAND_HZ = 2000.0;
	constexpr double REFERENCE_DISTANCE = 1.0; // m, far-field normalization
	constexpr double REFERENCE_PRESSURE = 1.0; // Pa per output unit
	constexpr int CAPACITY = 96;
}
