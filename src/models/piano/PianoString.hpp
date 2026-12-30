// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/piano/PianoResponse.hpp"

namespace instrument
{
	struct PianoString
	{
		double length, coreDiameter, linearDensity, windingDensity, tension;
		double inharmonicity, firstHz, secondHz, strikeFraction;
		double horizontalHz, longitudinalHz;
		PianoResponse response;
	};
}
