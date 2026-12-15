// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A step's values at one moment, outside the shared state (a copied pattern).
	struct StepValues
	{
		bool gate = false;
		bool slide = false;
		float velocity = 0.0f;
		int note = 0;
		float strikeZone = -1.0f;
		float hardness = -1.0f;
	};
}
