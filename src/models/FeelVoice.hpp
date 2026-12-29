// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// An interpreter shares preparation and recovery across the notes of a chord.
	struct FeelVoice
	{
		double time = -1.0, effort = 0.0, reserve = 0.0;
		double cost = 0.0, withheld = 0.0;
		int pitch = -1, previous = -1;
		double onset = -1.0, prior = -1.0;
	};
}
