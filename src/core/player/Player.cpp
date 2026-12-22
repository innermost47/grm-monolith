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
			lungs.fill(person, air, sampleRate);
		here = true;
		who = person;
		rate = sampleRate;
		larynx.start(who, rate);
		nose.tune(who, rate);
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

	void Player::rest()
	{
		lungs.rest();
		sniffs = false;
	}

	double Player::sniff() const { return sniffs ? nose.radiated() / breath::EAR_DISTANCE : 0.0; }

	double Player::blown(bool sniff)
	{
		lungs.sniff(sniff);
		const double share = std::max(0.0, lungs.push(true)) / wantedPressure;
		const bool gasping = lungs.inhaling() && !lungs.sniffing();
		lungs.spend(gasping ? -Lungs::gasp(lungs.pulling(breath::INTAKE_EFFORT)) : wantedFlow * std::sqrt(share)); // Bernoulli
		const double inwards = lungs.drawn();
		if (!sniffs && inwards > 0.0)
			nose.reset();
		sniffs = inwards > 0.0;
		if (sniffs)
		{
			nose.pressure(); // the breath imposes its flow, whatever the passages answer
			nose.advance(-inwards);
		}
		return gasping ? 0.0 : share;
	}
}
