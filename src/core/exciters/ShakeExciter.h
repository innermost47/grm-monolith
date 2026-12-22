// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/exciters/Exciter.h"

namespace instrument
{
	// Shaker, rattle, rain stick (PhISEM): grains collide at random with the shell while the shaken energy
	// decays; each collision is a tiny strike. Holding the note keeps shaking. Hardness sets the grain count.
	class ShakeExciter final : public Exciter
	{
	public:
		ShakeExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { held = false; }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override;
		void stop() override;
		// Counts the collisions, so that a set of bells can tell which one each of them hits.
		unsigned collisions() const { return hits; }

	private:
		double energy = 0.0;
		double energyDecay = 0.0;
		double collisionProbability = 0.0;
		double impulseScale = 0.0;
		double contactRise = 0.0; // with contactForce, two cascaded decays: a smooth contact t e^(-t/tau) / tau^2
		double contactForce = 0.0;
		double contactDecay = 0.0;
		double grainContact = 1.0;
		double sampleRate = 48000.0;
		void shakeAgain();
		double reshakeCountdown = 0.0, period = 1.0; // samples
		double beats = 0.0;
		bool onGrid = false, beatDue = false; // the transport moves, and has just reached a shake
		double shakeEnergy = 1.0;
		bool held = false;
		unsigned hits = 0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> uniform{0.0, 1.0};
	};
}
