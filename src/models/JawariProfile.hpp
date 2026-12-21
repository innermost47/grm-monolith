// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/StringBridgeConstants.hpp"

namespace instrument
{
	struct JawariProfile
	{
		double tangent = 0.0; // m from the base's left edge
		double distance[bridge::CONTACTS]{}; // m from the fixed end
		double threadPosition = 0.0, threadLift = 0.0; // m, loaded height above the local surface
		double spring = 0.0, damping = 0.0; // N/m, kg/s
		double gap[bridge::CONTACTS]{}; // m below the resting wire
	};
}
