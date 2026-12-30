// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/engine/CoreConstants.hpp"
#include "core/exciters/Exciter.h"

namespace instrument
{
	// Shaker, rattle, rain stick (PhISEM): grains collide at random with the shell while the shaken energy
	// decays; each collision is a tiny strike. Holding the note keeps shaking, or each note is one gesture of the hand,
	// never quite the same twice. Hardness sets the grain count.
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
		void beginGesture();
		void moveHand();
		double drawn(const double (&range)[2]);
		bool struck = false, once = false;
		double arriving = 0.0, arrivalStep = 0.0; // energy the hand is still giving, and how much a sample
		double returnEnergy = 0.0, returnCountdown = 0.0; // samples
		double reshakeCountdown = 0.0, period = 1.0; // samples
		double beats = 0.0;
		bool onGrid = false, beatDue = false; // the transport moves, and has just reached a shake
		double shakeEnergy = 1.0;
		bool held = false;
		unsigned hits = 0;
		std::minstd_rand rng;
		std::minstd_rand hand{EXCITER_NOISE_SEED + 3}; // its own, so a held shake draws its grains as before
		std::uniform_real_distribution<double> uniform{0.0, 1.0};
	};
}
