// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/CoreConstants.hpp"
#include "core/OnePoleLowpass.h"
#include "core/exciters/Exciter.h"
#include "core/exciters/StrikePulse.h"
#include "core/exciters/FeltHammer.h"

namespace instrument
{
	// Mallet, stick or beater: a Hertzian contact pulse whose length follows the hardness. Hammer or hand: a mass that
	// meets the moving body.
	class StrikeExciter final : public Exciter
	{
	public:
		void noteOn(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return pulse.isActive() || usesHammer(); }
		bool usesHammer() const { return hammer.isActive(); }
		void stop() override { pulse.stop(); hammer.stop(); }

	private:
		StrikePulse pulse;
		FeltHammer hammer;
		double amount = 0.0;
		double level = 1.0;
		// The skin of a hand does not land as one smooth body.
		std::minstd_rand rng{EXCITER_NOISE_SEED + 3};
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
		OnePoleLowpass texture, smoother;
		double texturePole = 0.0, textureGain = 0.0, textureKeep = 1.0;
	};
}
