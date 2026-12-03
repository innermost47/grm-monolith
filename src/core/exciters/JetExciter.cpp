// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/JetExciter.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace instrument
{
	JetExciter::JetExciter() : rng(EXCITER_NOISE_SEED) {}

	void JetExciter::noteOn(const ExcitationContext &c)
	{
		std::fill(std::begin(history), std::end(history), 0.0f);
		update(c);
		envelope.start(JET_ATTACK_SECONDS, JET_RELEASE_SECONDS, c.sampleRate);
	}

	void JetExciter::update(const ExcitationContext &c)
	{
		// Up to half hardness the jet speaks the fundamental; above it the player overblows towards the octave.
		const double overblow = std::clamp(2.0 * c.hardness - 1.0, 0.0, 1.0);
		const double periods = JET_DELAY_PERIODS_LOW + (JET_DELAY_PERIODS_HIGH - JET_DELAY_PERIODS_LOW) * overblow;
		delaySamples = std::clamp(static_cast<int>(periods * c.sampleRate / c.frequency), 1, JET_MAX_DELAY_SAMPLES - 1);
		velocityScale = std::max(c.targetVelocity(), 1e-12);
		drive = velocityScale * c.resistance() * JET_LOOP_GAIN;
	}

	double JetExciter::next(const DrivePoint &point)
	{
		history[writeIndex] = static_cast<float>(point.freeVelocity);
		int readIndex = writeIndex - delaySamples;
		if (readIndex < 0)
			readIndex += JET_MAX_DELAY_SAMPLES;
		writeIndex = (writeIndex + 1) % JET_MAX_DELAY_SAMPLES;

		const double gain = envelope.next();
		if (gain <= 0.0)
			return 0.0;
		// The jet blows into the pipe when the delayed acoustic velocity points out of it (hence the sign):
		// with a half-period delay the drive is in phase with the velocity of the fundamental.
		const double deflection = -std::tanh(history[readIndex] / velocityScale);
		return gain * drive * (deflection + JET_NOISE * noise(rng));
	}
}
