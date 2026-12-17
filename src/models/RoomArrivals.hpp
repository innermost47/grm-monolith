// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/ReflectionClass.hpp"

namespace instrument
{
	// Sounds arriving together share the existing wall filters and diffuse field.
	struct RoomArrivals
	{
		double directLeft = 0.0, directRight = 0.0, feed = 0.0;
		double left[REFLECTION_CLASS_COUNT] = {}, right[REFLECTION_CLASS_COUNT] = {};
	};
}
