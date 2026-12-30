// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ContactModel.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	double ContactModel::struckHardness(double hardness, double amount)
	{
		const double give = std::min(1.0, STRIKE_STICK_GIVE + 2.0 * (1.0 - STRIKE_STICK_GIVE) * (1.0 - hardness));
		return hardness * std::pow(amount, give);
	}

	double ContactModel::contactTime(double hardness, double velocity)
	{
		const double h = std::clamp(hardness, 0.0, 1.0);
		const double base = STRIKE_CONTACT_SOFT_SECONDS * std::pow(STRIKE_CONTACT_HARD_SECONDS / STRIKE_CONTACT_SOFT_SECONDS, h);
		return base * std::pow(std::max(velocity, STRIKE_MIN_VELOCITY), STRIKE_HERTZ_VELOCITY_EXPONENT);
	}
}
