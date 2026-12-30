// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/BowExciter.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	void BowExciter::noteOn(const ExcitationContext &c)
	{
		update(c);
		envelope.start(BOW_ATTACK_SECONDS, BOW_RELEASE_SECONDS, c.sampleRate);
	}

	void BowExciter::update(const ExcitationContext &c)
	{
		normalForce = c.force * c.velocity * BOW_NORMAL_FORCE_PER_UNIT;
		bowSpeed = BOW_SPEED_MIN + (BOW_SPEED_MAX - BOW_SPEED_MIN) * std::clamp(c.hardness, 0.0, 1.0);
	}

	double BowExciter::next(const DrivePoint &point)
	{
		const double gain = envelope.next();
		const double fn = gain * normalForce;
		if (gain <= 0.0 || fn <= 0.0 || point.admittance <= 0.0)
			return 0.0;

		// Implicit friction (Woodhouse's friction-curve / load-line intersection): the string velocity after this
		// sample is v = v_free + Y F. Sticking holds while the force needed stays below static friction.
		const double delta = gain * bowSpeed - point.freeVelocity;
		const double y = point.admittance;
		if (std::abs(delta) <= y * BOW_STATIC_FRICTION * fn)
			return delta / y;

		// Sliding: |s| = |delta| - Y Fn mu(|s|), mu(a) = mu_d + (mu_s - mu_d) v0 / (v0 + a), a quadratic in a = |s|.
		const double v0 = BOW_FRICTION_VELOCITY;
		const double k = std::abs(delta) - y * fn * BOW_DYNAMIC_FRICTION;
		const double b = v0 - k;
		const double c = v0 * (y * fn * (BOW_STATIC_FRICTION - BOW_DYNAMIC_FRICTION) - k);
		const double discriminant = b * b - 4.0 * c;
		if (discriminant < 0.0)
			return delta / y;
		const double a = 0.5 * (-b + std::sqrt(discriminant));
		const double mu = BOW_DYNAMIC_FRICTION + (BOW_STATIC_FRICTION - BOW_DYNAMIC_FRICTION) * v0 / (v0 + a);
		return (delta > 0.0 ? 1.0 : -1.0) * fn * mu;
	}
}
