// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::hammer
{
	// Stulov, Acta Acustica, section 9, eqs. 12–16. N is one-based.
	// What strikes the strings of an instrument: a hard ball, or the felt hammer that a piano has for the same note.
	constexpr const char *TOOL_ID = "strike_tool", *TOOLS[]{"Mallet", "Piano hammer"};
	enum Tool { Mallet, Felt };

	constexpr double MASS_G = 11.074, MASS_LINEAR = -0.074, MASS_QUADRATIC = 0.0001;
	constexpr double POWER = 3.7, POWER_LINEAR = 0.015;
	constexpr double MEMORY = 0.9894, MEMORY_LINEAR = 0.000088;
	constexpr double RELAX_US = 2.72, RELAX_LINEAR = -0.02, RELAX_QUADRATIC = 0.00009;
	constexpr double STIFFNESS = 15500.0, LOG_SLOPE = 0.059;
	constexpr double MICRO = 1.0e-6;
	constexpr double CONTACT_WIDTH = 0.005; // Hall & Askenfelt, 1988, lower width example
	constexpr double CHECK_DISTANCE = 0.015; // Kawai grand regulation, p. 20
	constexpr double GRAVITY = 9.80665; // standard gravity in m/s²
	constexpr double REFERENCE_SPEED = 2.1; // m/s, Bensa et al., Disklavier measurement
	constexpr double MAX_SPEED = 5.792; // m/s, Goebl & Bresin, example maximum
	constexpr int BISECTION_STEPS = 36; // numerical resolution, not a material constant
}
