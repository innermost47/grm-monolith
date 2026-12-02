// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ContactModel.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double ContactModel::contactTime(double hardness, double velocity)
	{
		const double h = std::clamp(hardness, 0.0, 1.0);
		const double base = STRIKE_CONTACT_SOFT_SECONDS * std::pow(STRIKE_CONTACT_HARD_SECONDS / STRIKE_CONTACT_SOFT_SECONDS, h);
		return base * std::pow(std::max(velocity, STRIKE_MIN_VELOCITY), STRIKE_HERTZ_VELOCITY_EXPONENT);
	}
}
