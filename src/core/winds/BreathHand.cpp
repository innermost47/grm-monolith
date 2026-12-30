// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/BreathHand.h"
#include <algorithm>
#include "core/winds/BreathHandConstants.hpp"

namespace instrument
{
	double BreathHand::kept(const HandControls &hand)
	{
		if (hand.vibrato >= hand.swept)
			return 1.0;
		const double least = std::max(0.0, 1.0 - hand.swept / breathhand::GRASP);
		return least + (1.0 - least) * hand.vibrato / hand.swept;
	}

	double BreathHand::calmed(const HandControls &hand, double velocity)
	{
		const double left = kept(hand);
		return left == 1.0 || velocity <= breathhand::CALM ? 1.0 : left + (1.0 - left) * breathhand::CALM / velocity;
	}

	double BreathHand::pushed(const HandControls &hand, double struck)
	{
		const double harder = std::max(0.0, 2.0 * hand.blown - 1.0);
		return struck + (1.0 - struck) * (hand.vibrato + harder - hand.vibrato * harder);
	}

	double BreathHand::let(const HandControls &hand) { return hand.blown < 0.0 ? 1.0 : std::min(1.0, 2.0 * hand.blown); }
}
