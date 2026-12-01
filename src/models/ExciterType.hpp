// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	enum ExciterType
	{
		ExciterStrike = 0,
		ExciterPluck = 1,
		ExciterBow = 2,
		ExciterBlow = 3,
		ExciterBreak = 4
	};

	constexpr int EXCITER_TYPE_COUNT = 5;
}
