// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/engine/CoreConstants.hpp"
#include "core/room/OnePoleLowpass.h"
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
		bool isActive() const override { return pulse.isActive() || hammer.isActive(); }
		bool feels() const { return hammer.isActive() || rest > 0.0; } // how the body moves under it
		void noteOff() override { held = false; }
		void stop() override { pulse.stop(); hammer.stop(); rest = 0.0; }

	private:
		double resting(const DrivePoint &point);
		StrikePulse pulse;
		FeltHammer hammer;
		double amount = 0.0;
		double level = 1.0;
		// A hand that stays on the head after its stroke.
		double rest = 0.0, weight = 0.0, settling = 0.0, dt = 0.0, left = 0.0; // left: s, it stays at least that long
		bool held = false;
		// The skin of a hand does not land as one smooth body.
		std::minstd_rand rng{EXCITER_NOISE_SEED + 3};
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
		OnePoleLowpass texture, smoother;
		double texturePole = 0.0, textureGain = 0.0, textureKeep = 1.0;
	};
}
