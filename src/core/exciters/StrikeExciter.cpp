// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/StrikeExciter.h"
#include "core/CoreConstants.hpp"
#include "core/exciters/ContactModel.h"

namespace instrument
{
	void StrikeExciter::noteOn(const ExcitationContext &c)
	{
		pulse.trigger(c.force * c.velocity * STRIKE_IMPULSE_SECONDS, ContactModel::contactTime(c.hardness, c.velocity), 1.0 / c.sampleRate);
	}

	double StrikeExciter::next(const DrivePoint &)
	{
		return pulse.next();
	}
}
