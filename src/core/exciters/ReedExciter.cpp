// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ReedExciter.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include <limits>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"

namespace instrument
{
	void ReedExciter::noteOn(const ExcitationContext &c)
	{
		player.take(c.singer, breath::FULL, c.sampleRate);
		turn = 0.0;
		since = played = 0;
		update(c);
		lastVelocity = 0.0;
		if (weighs)
		{
			gamma = gammaGoal;
			velocityScale = scaleGoal;
			glide = 1.0 - std::exp(-1.0 / (reeds::GLIDE * c.sampleRate));
			cane.rest(lips, c.sampleRate);
		}
		envelope.start(weighs ? c.reed.attack : REED_ATTACK_SECONDS, REED_RELEASE_SECONDS, c.sampleRate);
	}

	void ReedExciter::hold(const ExcitationContext &c)
	{
		// The jaw makes the vibrato: it bites and lets go, and pitch, loudness and brightness follow together.
		turn = std::fmod(turn + c.blow.vibratoRate * since / c.sampleRate, 1.0);
		since = 0;
		const double comes = std::clamp((played / c.sampleRate - c.blow.vibratoDelay) / flutes::VIBRATO_COMES, 0.0, 1.0);
		const double bite = reeds::VIBRATO_BITE * c.blow.vibrato * comes * std::sin(2.0 * PI * turn);
		lips = c.reed;
		lips.opening *= std::exp2(-reeds::BITE_OCTAVES * bite);
		lips.resonance *= std::exp2(reeds::BITE_STIFFENS * bite);
		cane.hold(lips, c.sampleRate);
		const double blowing = std::clamp(c.reedEffort, 0.0, 1.0);
		// Half of a breath controller is the breath the note asks for; under it the reed falls silent when nothing makes it speak any more.
		gammaGoal = blowing > 0.0 ? reeds::SOFTEST + (reeds::LOUDEST - reeds::SOFTEST) * std::sqrt(blowing) : 0.0;
		// The bank plays a light body lower, down to a mass where it stops: a pipe smaller than that must not be blown any faster.
		const double seen = std::min(1.0, c.modalMass / (OUTPUT_GAIN_MIN * OUTPUT_REFERENCE_MASS));
		scaleGoal = std::max(seen * c.velocityOf(c.force, 1.0) * reeds::LEVEL * (reeds::SOFT_SWING + (1.0 - reeds::SOFT_SWING) * blowing), 1e-12);
		load = c.reedLoad;
		follow(c, seen);
	}

	// Its air has already been given the speeds that keep the sound where it was (ResonatorBank): the pressure on the reed is read, and its flow
	// sent, on the scale of the new pipe at once. Only what the player does glides.
	void ReedExciter::follow(const ExcitationContext &c, double seen)
	{
		const double scale = seen / c.modalMass;
		if (played > 0)
			velocityScale *= scale / massScale;
		massScale = scale;
	}

	void ReedExciter::update(const ExcitationContext &c)
	{
		weighs = c.cane;
		if (weighs)
			hold(c);
		const double blowing = weighs ? c.reedEffort : c.effort();
		const auto between = [blowing](const double (&ends)[2]) { return ends[0] + (ends[1] - ends[0]) * blowing; };
		player.breathe(c.breathing, c.bars);
		player.blow(between(breath::REED_PRESSURE), between(breath::REED_FLOW));
		if (weighs)
			return;
		gamma = REED_GAMMA_MIN + (REED_GAMMA_MAX - REED_GAMMA_MIN) * std::sqrt(blowing);
		zeta = REED_ZETA_MIN + (REED_ZETA_MAX - REED_ZETA_MIN) * std::clamp(c.hardness, 0.0, 1.0);
		velocityScale = std::max(c.targetVelocity() * REED_LEVEL_CALIBRATION, 1e-12);
		drive = velocityScale * c.resistance() * REED_LOOP_GAIN;
	}

	// u = zeta (1 - g + p) sqrt(|g - p|) sign(g - p), none while the reed beats against the lay.
	double ReedExciter::flow(double g, double p) const
	{
		const double opening = 1.0 - g + p;
		if (opening <= 0.0)
			return 0.0;
		const double dp = g - p;
		return zeta * opening * std::sqrt(std::abs(dp)) * (dp >= 0.0 ? 1.0 : -1.0);
	}

	double ReedExciter::flowSlope(double g, double p) const
	{
		const double opening = 1.0 - g + p;
		if (opening <= 0.0)
			return 0.0;
		const double root = std::sqrt(std::abs(g - p));
		if (root <= 0.0)
			return -std::numeric_limits<double>::infinity();
		return g > p ? zeta * (root - opening / (2.0 * root)) : -zeta * (root + opening / (2.0 * root));
	}

	// r(p) = p - p0 - k u(p) is negative at min(p0, g - 1) (the valve is shut there) and positive at max(p0, g)
	// (the flow is reversed there): a root always lies in between.
	double ReedExciter::solve(double g, double p0, double k)
	{
		double lo = std::min(p0, g - 1.0);
		double hi = std::max(p0, g);
		double p = std::clamp(lastVelocity, lo, hi);
		for (int i = 0; i < REED_SOLVER_ITERATIONS; ++i)
		{
			const double r = p - p0 - k * flow(g, p);
			if (std::abs(r) <= REED_SOLVER_TOLERANCE)
				break;
			(r > 0.0 ? hi : lo) = p;
			const double slope = 1.0 - k * flowSlope(g, p);
			double next = (std::isfinite(slope) && slope > 0.0) ? p - r / slope : 0.5 * (lo + hi);
			if (!(next > lo && next < hi))
				next = 0.5 * (lo + hi);
			p = next;
		}
		return p;
	}

	double ReedExciter::blow(const DrivePoint &point, double gain)
	{
		gamma += glide * (gammaGoal - gamma);
		velocityScale += glide * (scaleGoal - velocityScale);
		const double swells = gain * gain * (3.0 - 2.0 * gain);
		return load * velocityScale * cane.next(gamma * swells * player.blown(), point.freeVelocity / velocityScale, std::max(point.admittance, 0.0) * load);
	}

	double ReedExciter::next(const DrivePoint &point)
	{
		++since;
		++played;
		const double gain = envelope.next();
		if (gain <= 0.0)
		{
			player.rest();
			return 0.0;
		}
		if (weighs)
			return blow(point, gain);
		const double g = gamma * gain * player.blown();
		// The body's velocity after this sample is v_free + Y F, with F = drive u: in target velocities,
		// p = p0 + k u(p).
		const double p0 = point.freeVelocity / velocityScale;
		const double k = std::max(point.admittance, 0.0) * drive / velocityScale;
		lastVelocity = solve(g, p0, k);
		return drive * flow(g, lastVelocity);
	}
}
