// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::roomkeys
{
	// Per module, on top of the phase shared by the whole room.
	constexpr const char *CURVE_ID = "room_key_curve";
	constexpr const char *PHASE_ID = "room_key_phase";
	// In the order of RoomKeyCurve.
	constexpr const char *CURVES[] = {"Zone", "Narrow zone", "Wide zone", "Low keys near", "High keys near", "Always near"};
}
