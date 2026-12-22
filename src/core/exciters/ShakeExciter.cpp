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
		beats = c.shake.beats;
		update(c);
		shakeEnergy = c.velocity;
		shakeAgain();
		held = true;
	}

	void ShakeExciter::shakeAgain()
	{
		energy += shakeEnergy;
		reshakeCountdown = period;
		beatDue = false;
	}

	void ShakeExciter::update(const ExcitationContext &c)
	{
		sampleRate = c.sampleRate;
		period = sampleRate / c.shake.hz;
		onGrid = c.shake.synced && c.shake.beats != beats;
		if (onGrid && std::floor(c.shake.beats) != std::floor(beats))
			beatDue = true;
		beats = c.shake.beats;
		grainContact = c.grainContact;
		// Hardness spans a few seeds to a cabasa's beads on a logarithmic scale: the ear hears ratios of density.
		const double span = static_cast<double>(SHAKE_GRAINS_MAX) / SHAKE_GRAINS_MIN;
		const int grains = static_cast<int>(std::lround(SHAKE_GRAINS_MIN * std::pow(span, std::clamp(c.hardness, 0.0, 1.0))));
		collisionProbability = grains * SHAKE_COLLISIONS_PER_GRAIN_HZ / sampleRate;
		energyDecay = std::exp(-1.0 / (SHAKE_ENERGY_DECAY_SECONDS * sampleRate));
		contactDecay = std::exp(-1.0 / (c.grainContact * sampleRate));
		// A full-energy collision is a strike shared among the grains.
		impulseScale = c.force * STRIKE_IMPULSE_SECONDS / std::sqrt(static_cast<double>(grains));
	}

	double ShakeExciter::next(const DrivePoint &)
	{
		--reshakeCountdown;
		if (held && !onGrid && reshakeCountdown <= 0.0)
			shakeAgain();
		if (beatDue)
		{
			// A note played just ahead of the beat has already made its shake.
			if (held && reshakeCountdown < 0.5 * period)
				shakeAgain();
			beatDue = false;
		}

		// The grains keep hitting at their own rate while they move; the fading shake makes the hits softer, not
		// rarer (Cook, PhISEM), so a shake never thins out into isolated clicks.
		if (energy > SILENT_ENERGY && uniform(rng) < collisionProbability)
		{
			++hits;
			const double impulse = impulseScale * energy * uniform(rng);
			// The contact rises and falls smoothly (t e^(-t/tau) / tau^2 carries the impulse J): a grain does not
			// jump to its full force, so a collision is not a step of white noise.
			contactRise += impulse / grainContact;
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
