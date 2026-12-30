// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/HandClock.h"
#include <algorithm>
#include <cmath>
#include "core/feel/answer/TimingConstants.hpp"

namespace instrument
{
	double HandClock::strike(double at, double force, int head, double landing)
	{
		const double firm = std::clamp(force, 0.0, 1.0);
		if (at < last - 1.0e-6) // the song moved back
			rest();
		const bool together = with >= 0 && std::abs(at - last) < 1.0e-4;
		if (together && hands[static_cast<std::size_t>(with)].head == head)
			return away; // a chord is one gesture
		// Each head has its hand; on one head they take turns.
		const bool same = hands[0].head == head && hands[1].head == head;
		int hand = hands[0].at <= hands[1].at ? 0 : 1;
		if (together)
			hand = 1 - with;
		else if (!same)
			for (int h = 0; h < 2; ++h)
				if (hands[static_cast<std::size_t>(h)].head == head && hands[static_cast<std::size_t>(1 - h)].head >= 0)
					hand = h;
		auto &mine = hands[static_cast<std::size_t>(hand)];
		const double tired = mine.head < 0 ? 0.0 : mine.force * std::exp(-(at - mine.at) / timing::RECOVERY);
		const double far = mine.head == head ? std::abs(landing - mine.landing) : mine.head < 0 ? 0.0 : 1.0;
		const double own = timing::HURRIED * tired + timing::LIGHT * (1.0 - firm) + timing::REACH * far * std::exp(-(at - mine.at) / timing::RECOVERY) - timing::RESTED;
		const double found = together ? away + timing::TWO_HANDS * (1.0 - 0.5 * firm) : own;
		mine = {at, firm, landing, head};
		last = at;
		away = found;
		with = hand;
		return found;
	}
}
