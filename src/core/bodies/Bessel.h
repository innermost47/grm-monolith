// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Bessel functions of the first kind. Apple's standard library has no std::cyl_bessel_j (the C++17 special
	// functions are optional there), so the instrument carries its own.
	class Bessel
	{
	public:
		// J_n(x) from Bessel's integral J_n(x) = (1 / pi) int_0^pi cos(n t - x sin t) dt (Abramowitz & Stegun 9.1.21),
		// by the trapezoidal rule: the integrand is smooth and periodic, so the rule converges geometrically; its
		// error is of the order of J_(2N-n)(x) with N = BESSEL_QUADRATURE_POINTS, far below double precision for
		// the orders and arguments of the membrane's modes.
		static double firstKind(int order, double x, int points = BESSEL_QUADRATURE_POINTS);
	};
}
