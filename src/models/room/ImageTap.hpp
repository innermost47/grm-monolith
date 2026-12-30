// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/ReflectionClass.hpp"

namespace instrument
{
	// One image source of a module, as the room plays it: its path's travel time (samples), its spreading 1/r and the
	// air's broadband loss split over the two outputs by its azimuth, the air's high-frequency slope along the path
	// (a one-pole low-pass), and the surfaces it was reflected by. Zero until the solver has run: silent.
	struct ImageTap
	{
		double length = 0.0;
		double gainLeft = 0.0;
		double gainRight = 0.0;
		double airPole = 0.0;
		ReflectionClass reflection = REFLECTION_WALL;
	};
}
