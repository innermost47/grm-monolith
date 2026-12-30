// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/StringBridge.hpp"
#include "models/strings/StringSet.hpp"
#include "core/bodies/BodyConstants.hpp"

namespace instrument::bridge
{
	// Creative curvature range, relative to the measured reference parabola.
	constexpr const char *CURVE_ID = "jawari_curve";
	constexpr float MIN_CURVE = 0.125f, MAX_CURVE = 8.0f;
	// What the strings meet: what is asked for, else the top of the bridge they stand on. Without a body it comes with them.
	constexpr BridgeTop topOf(int selection, int set, int kind, int carrier)
	{
		const BridgeTop own = body::known(kind) || carrier != BridgeAsBuilt ? body::bridgeOf(kind, carrier).top
							: set == Sitar ? body::BRIDGES[BridgeSitar].top : set == Tanpura ? body::BRIDGES[BridgeTanpura].top : BridgeTop{};
		return selection == FollowStringSet ? own : BridgeTop{selection == JawariBridge || selection == GuitarWithJawari, 0};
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

	// A Real-Time Synthesis Oriented Tanpura Model (DAFx-16), Table 1 and Eq. 7.
	// Empirical cotton support. Positions in mm from the fixed end, zero bypasses it.
	constexpr const char *THREAD_ID = "jawari_thread";
	constexpr int TANPURA_THREAD = 2; // 5 mm, DAFx-16 Fig. 6
	constexpr int THREAD_MM[]{0, 4, 5, 6, 7, 8};
	constexpr double BRIDGE_CENTRE = 0.010, THREAD_WIDTH = 0.0012; // m
	constexpr double THREAD_STIFFNESS = 1.2e5; // N/m
	constexpr double THREAD_DAMPING = 1.2; // kg/s, tabulated C3 simulation
	// DAFx-16 Eq. 3, Table 1: free-string amplitude decay versus wave number.
	constexpr double SIGMA_0 = 0.6, SIGMA_1 = 6.5e-3, SIGMA_3 = 5.0e-6;
	constexpr double THREAD_BAND_HZ = 20000.0;
}
