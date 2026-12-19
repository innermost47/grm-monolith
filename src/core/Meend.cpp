// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Meend.h"
#include <cmath>

namespace instrument
{
	namespace
	{
		double slanted(double segment, double pull) { return std::hypot(segment, pull); }
	}

	double Meend::tensionRatio(const MeendLaw &law, double pull)
	{
		const double elongation = slanted(law.speaking, pull) - law.speaking + slanted(law.behind, pull) - law.behind;
		return 1.0 + law.stiffness * elongation / (law.speaking + law.behind);
	}

	double Meend::lengthRatio(const MeendLaw &law, double pull)
	{
		return slanted(law.speaking, pull) / law.speaking;
	}

	double Meend::pitchRatio(const MeendLaw &law, double pull)
	{
		return std::sqrt(tensionRatio(law, pull)) / lengthRatio(law, pull);
	}

	double Meend::fingerForce(const MeendLaw &law, double pull)
	{
		return tensionRatio(law, pull) * (pull / slanted(law.speaking, pull) + pull / slanted(law.behind, pull));
	}
}
