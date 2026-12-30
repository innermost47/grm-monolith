// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/StrikeExciter.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/piano/HammerConstants.hpp"
#include "core/drums/HandConstants.hpp"
#include "core/exciters/ContactModel.h"

namespace instrument
{
	void StrikeExciter::noteOn(const ExcitationContext &c)
	{
		stop();
		level = 1.0;
		textureGain = 0.0;
		if (c.handSpeed > 0.0)
		{
			amount = 1.0;
			level = c.handLevel;
			hammer.strike(c.hammer, 1, c.handSpeed, c.sampleRate);
			rest = c.handRest;
			weight = 0.0;
			dt = 1.0 / c.sampleRate;
			settling = 1.0 - std::exp(-dt / hand::SETTLING);
			left = drums::REST_SECONDS;
			held = true;
			// Two equal poles, brought back to the wanted deviation.
			texturePole = std::exp(-2.0 * PI * hand::GRAIN_HZ / c.sampleRate);
			textureKeep = std::exp(-1.0 / (hand::GRAIN_SECONDS * c.sampleRate));
			textureGain = c.handGrain * std::sqrt(3.0 * std::pow(1.0 + texturePole, 3) / ((1.0 - texturePole) * (1.0 + texturePole * texturePole)));
			return;
		}
		amount = c.pianoAmount;
		if (amount > 0.0)
		{
			// A power law maps the reference and maximum control positions
			// to the two documented speeds without a dead zone at the top.
			const double exponent = std::log(instrument::hammer::MAX_SPEED / instrument::hammer::REFERENCE_SPEED)
								  / std::log(PARAM_FORCE_MAX / DEFAULT_STRIKE_FORCE);
			const double speed = instrument::hammer::REFERENCE_SPEED * std::pow(c.force / DEFAULT_STRIKE_FORCE, exponent);
			hammer.strike(c.hammer, c.strings, speed * c.velocity, c.sampleRate);
		}
		if (amount < 1.0)
			pulse.trigger(c.force * c.velocity * STRIKE_IMPULSE_SECONDS, ContactModel::contactTime(c.hardness, c.velocity * c.swing), 1.0 / c.sampleRate);
	}

	// The flesh follows the head and holds it back: F = -R v, with v the velocity this force leaves.
	double StrikeExciter::resting(const DrivePoint &point)
	{
		if (rest <= 0.0 || hammer.isActive())
			return 0.0;
		left -= dt;
		const bool stays = held || left > 0.0;
		weight += settling * ((stays ? rest : 0.0) - weight);
		if (!stays && weight < 1e-3 * rest)
			rest = 0.0;
		return -weight * point.freeVelocity / (1.0 + weight * point.admittance);
	}

	double StrikeExciter::next(const DrivePoint &point)
	{
		if (rest > 0.0 && !hammer.isActive())
			return resting(point);
		if (amount == 0.0)
			return pulse.next();
		const double pulseForce = (1.0 - amount) * pulse.next();
		DrivePoint contact = point;
		contact.freeVelocity += point.admittance * pulseForce;
		contact.admittance *= amount;
		// The body is linear: the hand meets it at its real amplitude, the instrument hears it at its own level.
		contact.displacement /= level;
		contact.freeVelocity /= level;
		const double force = level * hammer.next(contact);
		if (textureGain > 0.0 && force > 0.0)
		{
			textureGain *= textureKeep;
			return force * (1.0 + textureGain * smoother.process(texture.process(noise(rng), texturePole), texturePole));
		}
		return pulseForce + amount * force;
	}
}
