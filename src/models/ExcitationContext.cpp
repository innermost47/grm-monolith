// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/ExcitationContext.hpp"
#include <algorithm>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double ExcitationContext::targetVelocity() const
	{
		return SUSTAINED_LEVEL_RATIO * force * velocity * STRIKE_IMPULSE_SECONDS / modalMass;
	}

	double ExcitationContext::resistance() const
	{
		return 2.0 * damping * modalMass / std::max(coupling, MIN_DRIVE_COUPLING);
	}
}
