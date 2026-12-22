// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Player.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"

namespace instrument
{
	void Player::take(int person, double air, double sampleRate)
	{
		person = std::clamp(person, 0, SINGER_COUNT - 1);
		if (here && person == who && sampleRate == rate)
			lungs.hurry();
		else
			lungs.fill(physique::PEOPLE[person], air, sampleRate);
		here = true;
		who = person;
		rate = sampleRate;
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

	void Player::blow(double pressure, double flow)
	{
		wantedPressure = pressure;
		wantedFlow = flow;
		lungs.aim(pressure);
	}

	double Player::blown()
	{
		const double share = std::max(0.0, lungs.push(true)) / wantedPressure;
		const bool gasping = lungs.inhaling() && !lungs.sniffing();
		lungs.spend(gasping ? -breath::GASP_FLOW : wantedFlow * std::sqrt(share)); // Bernoulli
		return gasping ? 0.0 : share;
	}
}
