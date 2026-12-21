// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/Exciter.h"

namespace instrument
{
	// Finger or plectrum: pushes the body aside, then lets go. Hardness goes from flesh to plectrum.
	class PluckExciter final : public Exciter
	{
	public:
		void noteOn(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return index < pushSamples + releaseSamples; }
		bool pushing() const { return index < pushSamples; }
		void retune(const ExcitationContext &context);
		void stop() override { index = pushSamples + releaseSamples; }

	private:
		double peakForce = 0.0;
		int pushSamples = 0;
		int releaseSamples = 0;
		int index = 0;
		double releaseLength = 0.0;
	};
}
