// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/StringBridgeConstants.hpp"

namespace instrument
{
	struct JawariProfile
	{
		double tangent = 0.0; // m from the base's left edge
		double distance[bridge::CONTACTS]{}; // m from the resting tangent point
		double gap[bridge::CONTACTS]{}; // m below the resting wire
	};
}
