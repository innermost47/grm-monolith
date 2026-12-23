// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A step as chance writes it.
	struct DrawnStep
	{
		bool gate = false, hold = false, slide = false;
		int note = 60;
		float velocity = 0.0f;
	};
}
