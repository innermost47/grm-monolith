// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ShakeExciter.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SILENT_ENERGY = 1e-4;
		constexpr double SILENT_FORCE = 1e-12;
	}

	ShakeExciter::ShakeExciter() : rng(EXCITER_NOISE_SEED + 2) {}

	void ShakeExciter::noteOn(const ExcitationContext &c)
	{
		update(c);
		shakeEnergy = c.velocity;
		energy += shakeEnergy;
		held = true;
		reshakeCountdown = sampleRate / SHAKE_RESHAKE_HZ;
	}

	void ShakeExciter::update(const ExcitationContext &c)
	{
		sampleRate = c.sampleRate;
		const int grains = SHAKE_GRAINS_MIN + static_cast<int>((SHAKE_GRAINS_MAX - SHAKE_GRAINS_MIN) * std::clamp(c.hardness, 0.0, 1.0));
		collisionProbability = grains * SHAKE_COLLISIONS_PER_GRAIN_HZ / sampleRate;
		energyDecay = std::exp(-1.0 / (SHAKE_ENERGY_DECAY_SECONDS * sampleRate));
		contactDecay = std::exp(-1.0 / (SHAKE_COLLISION_SECONDS * sampleRate));
		// A full-energy collision is a strike shared among the grains.
		impulseScale = c.force * STRIKE_IMPULSE_SECONDS / std::sqrt(static_cast<double>(grains));
	}

	double ShakeExciter::next(const DrivePoint &)
	{
		if (held && --reshakeCountdown <= 0.0)
		{
			energy += shakeEnergy;
			reshakeCountdown = sampleRate / SHAKE_RESHAKE_HZ;
		}

		if (uniform(rng) < collisionProbability * std::min(1.0, energy))
		{
			const double impulse = impulseScale * std::sqrt(energy) * uniform(rng);
			// The contact rises and falls smoothly (t e^(-t/tau) / tau^2 carries the impulse J): a grain does not
			// jump to its full force, so a collision is not a step of white noise.
			contactRise += impulse / SHAKE_COLLISION_SECONDS;
		}

		contactRise *= contactDecay;
		contactForce = contactDecay * contactForce + (1.0 - contactDecay) * contactRise;
		const double force = contactForce;
		energy *= energyDecay;
		return force;
	}

	bool ShakeExciter::isActive() const
	{
		return held || energy > SILENT_ENERGY || std::abs(contactForce) + std::abs(contactRise) > SILENT_FORCE;
	}

	void ShakeExciter::stop()
	{
		energy = 0.0;
		contactForce = contactRise = 0.0;
		held = false;
	}
}
