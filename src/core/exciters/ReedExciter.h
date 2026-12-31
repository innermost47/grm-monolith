// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/CaneReed.h"
#include "core/exciters/Exciter.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"

namespace instrument
{
	// Reed or lips: a valve controlled by the pressure difference across it (clarinet, saxophone, brass,
	// didgeridoo). Force sets the blowing pressure, hardness the embouchure. The valve is solved implicitly
	// against the body it drives, so it stays stable however heavily the body is damped.
	class ReedExciter final : public Exciter
	{
	public:
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override
		{
			envelope.release();
			player.let();
		}
		void slur() override { player.slur(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		void playedBy(Musician &who) override { player.share(who.chest(0)); }
		bool isActive() const override { return envelope.isActive(); }
		double nasalSound() const override { return player.sniff(); }
		void stop() override
		{
			envelope.stop();
			player.leave();
		}

	private:
		// Dimensionless flow through the valve at mouth pressure g and body velocity p (in target velocities).
		double flow(double g, double p) const;
		// d flow / d p, infinite where the pressure difference vanishes.
		double flowSlope(double g, double p) const;
		// The body velocity p after this sample: p = p0 + k flow(g, p) (valve on the load line).
		double solve(double g, double p0, double k);

		void follow(const ExcitationContext &context, double seen); // a pipe that is not the one it was
		void hold(const ExcitationContext &context); // one of the instruments of the list
		double blow(const DrivePoint &point, double gain);

		SustainEnvelope envelope;
		CaneReed cane;
		bool weighs = false; // the blade has a weight; without one it answers at once
		ReedDesign lips;	 // as they are held
		double gammaGoal = 0.0, scaleGoal = 0.0, glide = 1.0;
		double load = 0.0, massScale = 1.0; // of the pipe: N.s/m, and the speed of its air for the same force
		double turn = 0.0; // of the vibrato, 0 to 1
		int since = 0, played = 0; // samples: from the last control, from the start of the note
		Player player{EXCITER_NOISE_SEED + 5};
		double gamma = 0.5;
		double zeta = 0.3;
		double velocityScale = 1.0;
		double drive = 0.0;
		double lastVelocity = 0.0; // the previous sample's solution, where the next search starts
	};
}
