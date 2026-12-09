// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AllpassDiffuser.h"
#include <algorithm>

namespace instrument
{
	void AllpassDiffuser::prepare(int delaySamples)
	{
		buffer.assign(static_cast<size_t>(std::max(1, delaySamples)), 0.0);
		reset();
	}

	void AllpassDiffuser::reset()
	{
		std::fill(buffer.begin(), buffer.end(), 0.0);
		pos = 0;
	}

	double AllpassDiffuser::process(double x, double gain)
	{
		const double delayed = buffer[static_cast<size_t>(pos)];
		const double fed = x + gain * delayed;
		buffer[static_cast<size_t>(pos)] = fed;
		pos = (pos + 1) % static_cast<int>(buffer.size());
		return delayed - gain * fed;
	}
}
