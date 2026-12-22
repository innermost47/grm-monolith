// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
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
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		const Lungs *lungs() const override { return &player.chest(); }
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

		SustainEnvelope envelope;
		Player player{EXCITER_NOISE_SEED + 5};
		double gamma = 0.5;
		double zeta = 0.3;
		double velocityScale = 1.0;
		double drive = 0.0;
		double lastVelocity = 0.0; // the previous sample's solution, where the next search starts
	};
}
