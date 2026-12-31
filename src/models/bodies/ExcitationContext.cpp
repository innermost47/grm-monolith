// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/bodies/ExcitationContext.hpp"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	double ExcitationContext::targetVelocity() const
	{
		return velocityOf(force, velocity);
	}

	double ExcitationContext::velocityOf(double playedForce, double playedVelocity) const
	{
		return SUSTAINED_LEVEL_RATIO * playedForce * playedVelocity * STRIKE_IMPULSE_SECONDS / modalMass;
	}

	double ExcitationContext::effortOf(double force, double velocity)
	{
		const double onScale = std::log(force / PARAM_FORCE_MIN) / std::log(PARAM_FORCE_MAX / PARAM_FORCE_MIN);
		return std::clamp(onScale, 0.0, 1.0) * std::clamp(velocity, 0.0, 1.0);
	}

	double ExcitationContext::resistance() const
	{
		return 2.0 * damping * modalMass / std::max(coupling, MIN_DRIVE_COUPLING);
	}
}
