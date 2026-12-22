// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Inhalation.h"

namespace instrument
{
	void Inhalation::begin(double volume, double seconds)
	{
		mean = volume / seconds;
		pace = 1.0 / seconds;
		done = 0.0;
	}

	double Inhalation::next(double dt)
	{
		if (!going())
			return 0.0;
		const double bend = done * (1.0 - done);
		done += pace * dt;
		return 30.0 * bend * bend * mean;
	}
}
