// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/BreathVariety.h"
#include <cmath>

namespace instrument
{
	double BreathVariety::next()
	{
		double sum = 0.0, breaths = 1.0;
		for (double &each : slow)
		{
			const double kept = std::exp(-1.0 / breaths);
			each = kept * each + std::sqrt(1.0 - kept * kept) * gauss(random);
			sum += each;
			breaths *= 4.0;
		}
		return sum / std::sqrt(static_cast<double>(MEMORIES));
	}
}
