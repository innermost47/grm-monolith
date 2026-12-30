// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BiquadCoefficients.hpp"

namespace instrument
{
	// What one delay of the room network loses per pass: a broadband gain, a one-pole low-pass (1 - p) / (1 - p z^-1)
	// and a graphic equalizer lifting the bands that decay more slowly. Zero until the solver has run: silent.
	struct LineLoss
	{
		double gain = 0.0;
		double pole = 0.0;
		BiquadCoefficients eq[ROOM_EQ_SECTIONS] = {};
	};
}
