// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where something that comes round is, in its own unit.
	struct LoopTurn
	{
		double place = 0.0;
		bool ends = false; // nearly
		bool plays = false;
	};
}
