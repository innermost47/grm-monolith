// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// When a hand struck, and how hard.
	struct FigureStroke
	{
		double quarter = 0.0;
		float strength = 0.0f;
		bool doubtful = false; // it may be an accompanist, back through a microphone
	};
}
