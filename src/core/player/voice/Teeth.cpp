// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Teeth.h"
#include <algorithm>
#include <cmath>
#include "core/player/MouthAnatomy.hpp"
#include "core/player/voice/AirwayConstants.hpp"

namespace instrument
{
	namespace
	{
		using namespace airway;

		double gap(double jaw) { return SHUT_GAP + std::max(0.0, anatomy::JAW.at(jaw)); } // cm
	}

	void Teeth::put(AirwayShape &mouth, double smaller, double jaw)
	{
		const double way = TEETH_ROW * gap(jaw) * smaller;
		for (int i = TEETH; i <= LAST_TOOTH; ++i)
		{
			// The narrower of the two, without a corner where one takes over from the other.
			const double a = 1.0 / mouth.area[i], b = 1.0 / way;
			mouth.area[i] = std::min(mouth.area[i], 1.0 / std::cbrt(a * a * a + b * b * b));
		}
	}

	double Teeth::struck(double jaw)
	{
		const double apart = (gap(jaw) - SHUT_GAP) / HISS_GAP;
		return std::exp(-apart * apart);
	}
}
