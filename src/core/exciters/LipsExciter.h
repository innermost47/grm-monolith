// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/exciters/Exciter.h"
#include "core/exciters/LipTract.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"

namespace instrument
{
	class LipsExciter final : public Exciter
	{
	public:
		LipsExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return envelope.isActive(); }
		double nasalSound() const override { return player.sniff(); }
		void stop() override
		{
			envelope.stop();
			player.leave();
		}
		// Voice gating of the lip flow at the last sample, unit mean square, 1 without a voice.
		double voiceGate() const { return gate; }

	private:
		SustainEnvelope envelope;
		LipTract tract;
		Player player{EXCITER_NOISE_SEED + 6};
		std::minstd_rand rng{EXCITER_NOISE_SEED + 2};
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
		double scale = 1.0, drive = 0.0, blowing = 0.0;
		double opening = 0.0, speed = 0.0;
		double rotation = 0.0, targetRotation = 0.0, smoothing = 0.0;
		double amount = 0.0, targetAmount = 0.0;
		double call = 0.0, targetCall = 0.0, phase = 0.0, phaseStep = 0.0;
		double cheeks = 0.0, inhalation = 0.0, inhaleStep = 0.0;
		double jetRatio = 1.0;
		double targetStep = 0.0, sourceDepth = 0.0, cheekDrop = 0.0, apertureDrop = 0.0, attackSeconds = 0.0;
		double gate = 1.0;
		bool breathing = false, sniffing = false, phonation = false;
	};
}
