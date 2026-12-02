// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/ExcitationContext.hpp"
#include "core/CoreConstants.hpp"

namespace instrument
{
	double ExcitationContext::targetVelocity() const
	{
		return force * velocity * STRIKE_IMPULSE_SECONDS / modalMass;
	}
}
