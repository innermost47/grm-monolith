// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How the notes of a track are drawn this time.
	struct DiceThrow
	{
		double intensity = 0.5;
		bool goesOn = false; // from what is there; else all of it is new
	};
}
