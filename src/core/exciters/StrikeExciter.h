// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/Exciter.h"
#include "core/exciters/StrikePulse.h"
#include "core/exciters/FeltHammer.h"

namespace instrument
{
	// Mallet, stick, beater or hammer: a Hertzian contact pulse whose length follows the hardness.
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
	};
}
