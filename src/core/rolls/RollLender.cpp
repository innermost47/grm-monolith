// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/RollLender.h"
#include <utility>

namespace instrument
{
	void RollLender::follow()
	{
		if (forgotten.exchange(false))
			seen = {};
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto id = data.shown(t), from = std::exchange(seen[static_cast<std::size_t>(t)], id);
			data.inherit(id, from);
		}
	}
}
