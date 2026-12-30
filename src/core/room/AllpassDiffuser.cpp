// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/AllpassDiffuser.h"
#include <algorithm>

namespace instrument
{
	void AllpassDiffuser::prepare(int delaySamples)
	{
		delay = std::max(1, delaySamples);
		buffer.prepare(delay);
	}

	void AllpassDiffuser::reset()
	{
		buffer.clear();
	}

	double AllpassDiffuser::process(double x, double gain)
	{
		const double delayed = buffer.read(delay);
		const double fed = x + gain * delayed;
		buffer.write(fed);
		return delayed - gain * fed;
	}
}
