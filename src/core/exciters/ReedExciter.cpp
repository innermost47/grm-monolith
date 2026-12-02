// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ReedExciter.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void ReedExciter::noteOn(const ExcitationContext &c)
	{
		update(c);
		envelope.start(REED_ATTACK_SECONDS, REED_RELEASE_SECONDS, c.sampleRate);
	}

	void ReedExciter::update(const ExcitationContext &c)
	{
		const double blowing = std::clamp(c.force / PARAM_FORCE_MAX * c.velocity, 0.0, 1.0);
		gamma = REED_GAMMA_MIN + (REED_GAMMA_MAX - REED_GAMMA_MIN) * std::sqrt(blowing);
		zeta = REED_ZETA_MIN + (REED_ZETA_MAX - REED_ZETA_MIN) * std::clamp(c.hardness, 0.0, 1.0);
		velocityScale = std::max(c.targetVelocity(), 1e-12);
		drive = velocityScale * c.resistance() * REED_LOOP_GAIN;
	}

	double ReedExciter::next(const DrivePoint &point)
	{
		const double gain = envelope.next();
		if (gain <= 0.0)
			return 0.0;
		const double g = gamma * gain;
		const double p = point.freeVelocity / velocityScale;
		const double opening = 1.0 - g + p;
		if (opening <= 0.0)
			return 0.0; // the reed beats against the lay: no flow
		const double dp = g - p;
		const double flow = zeta * opening * std::sqrt(std::abs(dp)) * (dp >= 0.0 ? 1.0 : -1.0);
		return drive * flow;
	}
}
