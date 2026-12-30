// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>

namespace instrument
{
	// What a metal wire loses by itself, whatever it stands on: to the air that clings to it, to the air it stirs, inside
	// its metal, and in its bending. The amplitude of a partial at `hz` falls at rate(hz), in 1/s (WireLossSolver).
	struct WireLoss
	{
		double still = 0.0, stirred = 0.0, inner = 0.0, bending = 0.0;

		bool known() const { return inner > 0.0; }
		double rate(double hz) const { return still + stirred * std::sqrt(hz) + hz * (inner + bending * hz * hz); }

		// The same metal, its diameter and its tension multiplied.
		WireLoss resized(double diameter, double tension) const
		{
			const double section = diameter * diameter;
			return {still / section, stirred / diameter, inner, bending * section * section * section / (tension * tension)};
		}
	};
}
