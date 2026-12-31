// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How full the lungs of a module's player are (a share of what they can hold), as the last block left them.
	struct BreathReading
	{
		float air = -1.0f; // negative: nobody blows
		bool inhaling = false;
		bool blowing = false; // a note sounds
		bool endless = false; // it never runs out
		bool present() const { return air >= 0.0f; }
	};
}
