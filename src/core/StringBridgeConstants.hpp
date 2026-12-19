// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/StringBridge.hpp"
#include "models/StringSet.hpp"

namespace instrument::bridge
{
	// Creative curvature range, relative to the measured reference parabola.
	constexpr const char *CURVE_ID = "jawari_curve";
	constexpr float MIN_CURVE = 0.125f, MAX_CURVE = 8.0f;
	constexpr bool usesJawari(int selection, int set)
	{
		return selection == JawariBridge || selection == GuitarWithJawari || (selection == FollowStringSet && set == Sitar);
	}

	constexpr const char *NAMES[StringBridgeCount]{
		"Bridge - follow string set", "Fixed bridge", "Guitar - plate and air",
		"Sitar - jawari", "Guitar with jawari"};

	// Christensen & Vistisen, JASA 68 (1980), Fig. 5 and p. 763.
	constexpr double LOWER_HZ = 102.0, HOLE_HZ = 124.0, UPPER_HZ = 214.0;
	constexpr double LOWER_Q = 29.0, UPPER_Q = 25.8;
	constexpr double PLATE_MASS = 0.080; // kg, example in the paper
	constexpr double PISTON_AREA = 0.055; // m^2, same example

	// Vyasarayani et al., JASA (2009), Eq. 3 and measured sitar.
	constexpr double PARABOLA_BASE = 0.300, HEIGHT = 0.013, RIGHT_END = 0.173; // m
	constexpr int CONTACTS = 4; // numerical resolution of the exposed lip
}
