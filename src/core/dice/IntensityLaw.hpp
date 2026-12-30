// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "models/dice/IntensitySpan.hpp"

namespace instrument
{
	// How intense a throw of the dice is, 0 to 1: every rule moves with it, together.
	class IntensityLaw
	{
	public:
		static constexpr double USUAL = 0.5;
		explicit IntensityLaw(double intensity = USUAL) : value(std::clamp(intensity, 0.0, 1.0)) {}

		double operator()(const IntensitySpan &span) const
		{
			return value < USUAL ? span.calm + (span.usual - span.calm) * value / USUAL : span.usual + (span.full - span.usual) * (value - USUAL) / (1.0 - USUAL);
		}

		double intensity() const { return value; }
		bool reaches(double intensity) const { return value >= intensity; }

	private:
		double value;
	};
}
