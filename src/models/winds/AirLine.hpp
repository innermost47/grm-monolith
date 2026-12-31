// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/BreathMark.hpp"

namespace instrument
{
	// The air of whoever blows a phrase, foreseen from one end of it to the other.
	struct AirLine
	{
		double step = 0.0; // quarters between two of the shares below
		std::vector<float> first;		// of what the lungs can hold, as the music starts with full lungs
		double turned = 0.0;			// where the loop goes on from
		std::vector<float> again;		// the second time round, from there; empty without a loop
		std::vector<BreathMark> gasps, gaspsAgain; // where they stop to breathe, though nobody has written it
		bool endless = false;			// it never runs out
		bool runsOut() const { return !gasps.empty() || !gaspsAgain.empty(); }
		float at(double position, bool secondTime) const
		{
			const auto &line = secondTime ? again : first;
			const double place = step > 0.0 ? (position - (secondTime ? turned : 0.0)) / step : -1.0;
			return place >= 0.0 && place < static_cast<double>(line.size()) ? line[static_cast<std::size_t>(place)] : -1.0f;
		}
	};
}
