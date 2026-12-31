// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The reed instruments a closed pipe or a cone can be. The order is saved in sessions: append only.
	enum ReedId : int
	{
		ReedPlain = 0,
		ReedClarinet,
		ReedBassClarinet,
		ReedDuduk,
		ReedCrumhorn,
		ReedSaxophone,
		ReedOboe,
		ReedBassoon,
		ReedShehnai,
		ReedCount
	};
}
