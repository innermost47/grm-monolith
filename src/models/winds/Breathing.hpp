// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a player does when the air runs out. The order is saved in sessions: append only.
	enum Breathing : int
	{
		EndlessBreath = 0,
		RunsOut,		 // stops to breathe in
		CircularBreath, // breathes in through the nose while the cheeks blow
		BREATHING_COUNT
	};
}
