// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/FoldAnatomy.hpp"

// The lips of someone who plays a drone. No measured mechanics of a player's lips were found: these are estimates. The part
// that vibrates is about as long as the narrow end of a didgeridoo is wide, and a millimetre or so deep. Among the lips of
// that size, these start by themselves in any mouth and stay shut for a third to a half of each period, as filmed lips do
// (Tarnopolsky et al., "Vocal tract resonances and the sound of the Australian didjeridu", JASA 119, 2006).
namespace instrument::anatomy
{
	constexpr FoldAnatomy LIP{0.020, 0.0071, 0.00125, 0.0, 0.0095};
	constexpr double LIP_HOLD_HZ = 64.0;	// the drone they are drawn for; other notes take lips smaller or larger as a whole
	constexpr double LIP_DAMPING = 0.5, LIP_EDGE_DAMPING = 1.2; // of critical: lips are flesh. Less, and they sing with the mouth, not the bore
	constexpr double LIP_LINK = 2.5;	// between their inner and outer halves, over the spring of each
	constexpr double LIP_CHANNEL = 0.004;	// m, of air between them
	constexpr double LIP_SMALLEST = 0.12, LIP_LARGEST = 2.2;
}
