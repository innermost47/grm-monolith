// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/feel/FeelConstants.hpp"

namespace instrument
{
	// How far the energy may take the strokes of a module: at its lightest, where it stands, and at its firmest. All in odds of
	// effort against what is written, so that 0 is the score.
	struct FeelRange
	{
		static double odds(double effort)
		{
			const double e = std::clamp(effort, 0.01, 0.99);
			return std::log(e / (1.0 - e));
		}
		static double effort(double odds) { return 1.0 / (1.0 + std::exp(-odds)); }

		double low = odds(feel::LEAST), middle = 0.0, high = odds(feel::MOST);

		bool operator==(const FeelRange &other) const { return low == other.low && middle == other.middle && high == other.high; }

		// As the knobs say it: what becomes of a stroke written halfway. The middle holds the two others apart.
		static FeelRange of(double least, double usual, double most)
		{
			const double at = odds(usual);
			return {std::min(odds(least), at), at, std::max(odds(most), at)};
		}

		// energy: -LIFT to LIFT, 0 at rest.
		double at(double energy) const
		{
			const double share = std::clamp(energy / feel::LIFT, -1.0, 1.0);
			return middle + share * (share < 0.0 ? middle - low : high - middle);
		}

		// The energy of one who rests that far under its middle, never far down whatever is asked: a soft drone does not make it mute.
		double restingAt(double under) const
		{
			const double room = middle - low;
			return room > 0.0 ? feel::LIFT * std::clamp(under / room, -feel::DEEPEST_REST, 0.0) : 0.0;
		}
	};
}
