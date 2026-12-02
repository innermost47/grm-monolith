// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/Exciter.h"
#include "core/exciters/SustainEnvelope.h"

namespace instrument
{
	// Bow: rosin friction against the body's velocity at the bow point, sustained while the note is held.
	// Force sets the bow pressure, hardness the bow speed.
	class BowExciter final : public Exciter
	{
	public:
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return envelope.isActive(); }
		void stop() override { envelope.stop(); }

	private:
		SustainEnvelope envelope;
		double normalForce = 0.0;
		double bowSpeed = 0.0;
	};
}
