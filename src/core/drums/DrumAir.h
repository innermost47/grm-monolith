// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/drums/AirMode.hpp"
#include "models/drums/DrumHead.hpp"

namespace instrument
{
	// A goblet drum as one body: the circles of its head, the air its shell holds (a spring) and the plug of air in its
	// throat (a mass). The head pushes the air wherever it is struck, and the air pushes the head back:
	//   M q_n'' = -M w_n^2 q_n - A s_n p,  I X'' = p,  p = K (sum A s_n q_n - X)
	// with s_n the mean of circle n over the head, X the volume through the throat, K = rho c^2 / V. Its modes are the
	// roots of 1 = K (1 / (I w^2) - sum (A s_n)^2 / (M (w_n^2 - w^2))), one between each two circles.
	class DrumAir
	{
	public:
		static constexpr int MODES = AirMode::CIRCLES;
		// circleHz and swept: the head alone, `count` circles from the lowest. Returns how many modes were written.
		static int solve(const DrumHead &drum, double diameter, double headMass, const double *circleHz, const double *swept, int count,
						 std::array<AirMode, MODES> &modes);
	};
}
