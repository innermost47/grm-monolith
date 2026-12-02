// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/Exciter.h"
#include "core/exciters/SustainEnvelope.h"

namespace instrument
{
	// Reed or lips: a valve controlled by the pressure difference across it (clarinet, saxophone, brass,
	// didgeridoo). Force sets the blowing pressure, hardness the embouchure.
	class ReedExciter final : public Exciter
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
		double gamma = 0.5;
		double zeta = 0.3;
		double velocityScale = 1.0;
		double drive = 0.0;
	};
}
