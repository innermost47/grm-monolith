// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "core/feel/GaitEar.h"
#include "core/feel/MirrorConstants.hpp"

namespace instrument
{
	// The gait of an accompanist, from bar to bar: plain, twice as fast, or half as fast. He changes for a whole bar that says so, and a
	// speed between two gaits leaves him where he is.
	class GaitHold
	{
	public:
		// speed: see GaitEar.
		void turn(double speed)
		{
			if (speed == GaitEar::SILENT)
			{
				if (++silent >= mirror::GAIT_STAYS)
					now = 0;
				return;
			}
			silent = 0;
			if (speed == GaitEar::UNCLEAR || speed > mirror::RUNS || speed < -mirror::HARDLY)
				return; // nobody runs after a flourish
			const double size = std::abs(speed);
			if (size >= mirror::CHANGES)
				now = speed > 0.0 ? 1 : -1;
			else if (size <= mirror::RETURNS)
				now = 0;
		}
		int gait() const { return now; }

	private:
		int now = 0, silent = 0;
	};
}
