// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <limits>
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/RawMode.hpp"

namespace instrument
{
	// Fixed-capacity list of raw modes, filled by a topology without any heap allocation.
	struct ModeBuffer
	{
		RawMode items[MAX_RAW_MODES];
		int count = 0;
		int stringLimit = MODES_PER_MODULE;
		double upperHz = std::numeric_limits<double>::infinity();

		void push(const RawMode &mode)
		{
			if (count < MAX_RAW_MODES)
				items[count++] = mode;
		}

		RawMode *begin() { return items; }
		RawMode *end() { return items + count; }
		const RawMode *begin() const { return items; }
		const RawMode *end() const { return items + count; }
	};
}
