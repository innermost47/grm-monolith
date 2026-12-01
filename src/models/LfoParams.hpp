// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	struct LfoParams
	{
		int wave = 0;
		int target = 0;
		double rate = 2.0;
		double depth = 0.0;
	};
}
