// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <cstdint>

namespace instrument
{
	// How a take comes and goes, in frames of what is heard of it.
	struct TakeFades
	{
		std::int64_t in = 0, out = 0;
		bool operator==(const TakeFades &other) const { return in == other.in && out == other.out; }

		// A slow start and a slow end, with no corner; the same curve is drawn and heard.
		static double curve(double part) { return part <= 0.0 ? 0.0 : part >= 1.0 ? 1.0 : 0.5 - 0.5 * std::cos(3.14159265358979323846 * part); }
		double gain(std::int64_t at, std::int64_t length) const
		{
			const double coming = in > 0 ? curve(static_cast<double>(at) / static_cast<double>(in)) : 1.0;
			return coming * (out > 0 ? curve(static_cast<double>(length - at) / static_cast<double>(out)) : 1.0);
		}
	};
}
