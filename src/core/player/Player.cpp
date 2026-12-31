// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Player.h"
#include <algorithm>
#include <cmath>
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/voice/VocalAnatomy.hpp"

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
		lips.start(rate);
		shout = cry = shut = 0.0;
	}

	void Player::sing(double hz, double breath, double gap, double leak, double size)
	{
		larynx.sing(hz, gap, leak, size);
		lungs.aim(breath * larynx.threshold());
	}

	double Player::sung(double bend, double support)
	{
		const double push = lungs.push(larynx.closed());
		const double flow = larynx.next(bend, push * support, lungs.inhaling());
		lungs.spend(flow);
		return flow;
	}

	void Player::say(Speaker &mouth, const ThroatHold &hold, double breath, double length)
	{
		mouth.sing(hold, length);
		lungs.aim(breath * mouth.threshold());
	}

	double Player::said(Speaker &mouth, double bend, double support)
	{
		const double push = lungs.push(mouth.closed());
		const double heard = mouth.next(bend, push * support, lungs.inhaling());
		lungs.spend(mouth.flow());
		return heard;
	}

	void Player::blow(const AirAsked &note)
	{
		wantedPressure = note.pressure;
		wantedFlow = note.flow;
		lungs.aim(note.pressure);
	}

	void Player::buzz(double hold, double size, double note, double pressure, double flow)
	{
		blow({pressure, flow});
		lips.buzz(hold, size, note, flow * (1.0 + breath::SHOUTING_FLOW * cry));
	}

	void Player::call(double hz, double strength)
	{
		const double ajar = 0.5 * breath::PLAYING_GLOTTIS / physique::PEOPLE[who].folds.length;
		larynx.sing(hz, ajar * std::pow(breath::SHOUTING_GAP / ajar, strength), 0.0);
		const double push = strength * breath::SHOUT * larynx.threshold();
		if (shout == 0.0 && push > 0.0)
			larynx.ready();
		shout = push;
		cry = strength;
	}

	double Player::buzzed(double support, bool sniff, double beyond, double impedance)
	{
		const double pressure = wantedPressure * support * blown(sniff);
		const bool cheeks = lungs.sniffing();
		shut += ((cheeks ? 1.0 : 0.0) - shut) / (breath::TONGUE_SECONDS * rate);
		const double above = lips.throatPressure();
		const double throat = larynx.pass(above, lips.throatImpedance() + shut * breath::SHUT_OFF, 1.0, shout * support * (1.0 - shut), cheeks);
		return lips.next(pressure, throat, beyond, impedance);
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
		const double share = lungs.give({wantedPressure, lips.closed() ? 0.0 : wantedFlow});
		const double inwards = lungs.drawn();
		if (!sniffs && inwards > 0.0)
			nose.reset();
		sniffs = inwards > 0.0;
		if (sniffs)
		{
			nose.pressure(); // the breath imposes its flow, whatever the passages answer
			nose.advance(-inwards);
		}
		return share;
	}
}
