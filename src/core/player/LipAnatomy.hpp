// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/LipHold.hpp"

// The lips of someone who plays a didgeridoo. No measured mechanics of such lips were found: these are estimates, about as
// long as the narrow end of the instrument is wide. Their opening was filmed (Tarnopolsky et al., "Vocal tract resonances
// and the sound of the Australian didjeridu", JASA 119, 2006): shut for half of each period, then up to 110 to 140 mm^2.
// Narrower, they would choke the flow themselves and the mouth behind them would not be heard.
namespace instrument::anatomy
{
	// For a drone they are slack, and only their edge flutters: among the light edges that open like the film, one that
	// stays with the bore on any key, in any mouth.
	constexpr LipHold SLACK_LIPS{{0.027, 0.0071, 0.0001, 0.0, 0.0095}, 0.45, 0.7, 0.08, 0.2, 9e4, 2.2, 2.3, 0.01, 1.7, 0.7, 6.0};
	// For a toot, or a P, they are held as on a trumpet: the flesh moves as a whole, and rings longer.
	constexpr LipHold TIGHT_LIPS{{0.020, 0.0071, 0.00125, 0.0, 0.0095}, 0.5, 0.0625, 0.15, 2.5, 1e6, 3.0, 1.0, 0.004, 2.6, 0.489, 1.95};
	constexpr double LIP_HOLD_HZ = 64.0;	// the drone they are drawn for; other notes take lips smaller or larger as a whole
	constexpr double LIP_SMALLEST = 0.12, LIP_LARGEST = 2.2;
}
