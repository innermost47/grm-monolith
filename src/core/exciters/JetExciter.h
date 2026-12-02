// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/CoreConstants.hpp"
#include "core/exciters/Exciter.h"
#include "core/exciters/SustainEnvelope.h"

namespace instrument
{
	// Air jet against an edge (flute, recorder, organ flue): the jet follows the acoustic velocity of the
	// mouth after its travel delay and saturates on the edge. Hardness shortens the delay (overblowing).
	class JetExciter final : public Exciter
	{
	public:
		JetExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return envelope.isActive(); }
		void stop() override { envelope.stop(); }

	private:
		SustainEnvelope envelope;
		float history[JET_MAX_DELAY_SAMPLES] = {};
		int writeIndex = 0;
		int delaySamples = 1;
		double velocityScale = 1.0;
		double drive = 0.0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
	};
}
