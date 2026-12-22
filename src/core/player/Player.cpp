// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Player.h"
#include <algorithm>
#include "core/player/Physiques.hpp"

namespace instrument
{
	void Player::arrive(int person, double air, double sampleRate)
	{
		who = std::clamp(person, 0, SINGER_COUNT - 1);
		rate = sampleRate;
		lungs.fill(physique::PEOPLE[who], air, sampleRate);
		larynx.start(who, sampleRate);
	}

	void Player::begin()
	{
		lungs.hurry();
		larynx.start(who, rate);
	}

	void Player::sing(double hz, double breath, double gap, double leak)
	{
		larynx.sing(hz, gap, leak);
		lungs.aim(breath * larynx.threshold());
	}

	double Player::sung(double bend, double support)
	{
		const double push = lungs.push(larynx.closed());
		const double flow = larynx.next(bend, push * support, lungs.inhaling());
		lungs.spend(flow);
		return flow;
	}
}
