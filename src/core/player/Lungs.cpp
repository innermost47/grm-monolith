// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Lungs.h"
#include <algorithm>
#include <cmath>
#include "core/player/Physiques.hpp"

namespace instrument
{
	void Lungs::fill(int person, double share, double sampleRate)
	{
		const auto &physique = physique::PEOPLE[person];
		dt = 1.0 / sampleRate;
		nose.tune(person);
		capacity = physique.vitalCapacity;
		volume = share * capacity;
		muscles.tune(physique);
		wanted = pressure = pull = through = 0.0;
		cheeks = breath::CHEEKS;
		drawing = gasp(pulling(breath::INTAKE_EFFORT));
		breathingIn = asked = false;
	}

	void Lungs::aim(double target)
	{
		wanted = target;
		if (pressure == 0.0)
			pressure = target;
	}

	void Lungs::hurry() { breathingIn = breathingIn && air() < breath::ENOUGH; }

	double Lungs::pulling(double effort) const { return effort * muscles.inwards(air()); }

	double Lungs::gasp(double pull) { return breath::GASP_FLOW * std::sqrt(pull / breath::GASP_PULL); }

	// The air chooses the bar line, or the beat, the next breath ends on: the last one reached with the note still held, and
	// with no more gone than one breath brings back. Blowing harder empties the lungs faster and the cheeks too, which
	// leaves less time to draw: the breaths come closer together for both reasons.
	void Lungs::count(const BarClock &clock)
	{
		timed = habit == CircularBreath && clock.seconds > 0.0;
		if (!timed)
			return;
		const double spare = volume - capacity * muscles.needed(wanted / breath::SUSTAINED);
		const double back = cheeked ? breath::CHEEKS * (nose.flow(pulling(breath::SNIFF_EFFORT)) / spending - 1.0) : capacity; // the cheeks are filled again
		const double missing = breath::FULL * capacity - volume;
		const double half = std::fmod(clock.beats, 2.0) == 0.0 ? 0.5 : 1.0; // three beats have no middle one
		for (const double phrase : {2.0, 1.0, half, 1.0 / clock.beats})
		{
			const double phrases = clock.bars / phrase;
			wait = clock.seconds * phrase * (1.0 - (phrases - std::floor(phrases)));
			if (const double gone = wait * spending; gone <= spare && missing + gone <= back)
				break;
		}
	}

	// A breath in time ends as the bar begins, so it starts as early as it is long.
	bool Lungs::due() const
	{
		const double missing = breath::FULL * capacity - volume;
		if (!timed || missing <= breath::SPENT * capacity)
			return false;
		if (!cheeked)
			return wait <= missing / drawing + breath::CLOSING_SECONDS;
		return wait <= std::min(missing / nose.flow(pulling(breath::SNIFF_EFFORT)), cheeks / spending) + breath::DIAPHRAGM_SECONDS;
	}

	bool Lungs::satisfied() const
	{
		if (habit == CircularBreath && cheeked)
			return cheeks <= 0.0 || air() >= breath::FULL || (inTime && left <= 0.0);
		return inTime ? left <= 0.0 || air() >= breath::FULL : air() >= breath::CATCH;
	}

	double Lungs::push(bool ready)
	{
		double target = wanted;
		wait -= dt;
		left -= dt;
		if (habit != EndlessBreath)
		{
			const double held = std::min(wanted, breath::SUSTAINED * muscles.outwards(air()));
			const bool circular = habit == CircularBreath && cheeked;
			if (breathingIn)
				breathingIn = !satisfied();
			else if (inTime = due(); inTime || (circular ? !timed && air() < breath::SNIFF_UNDER : held < breath::GIVES_UP * wanted))
			{
				breathingIn = true;
				left = cheeked ? wait : wait - breath::CLOSING_SECONDS;
			}
			target = !breathingIn ? (ready ? held : 0.0) : -pulling(breath::INTAKE_EFFORT);
		}
		else
			breathingIn = false;
		const bool sniff = sniffing();
		if (sniff)
			target = breath::CHEEK_PUSH * wanted;
		pressure += dt / breath::PUSH_SECONDS * (target - pressure);
		pull += dt / breath::DIAPHRAGM_SECONDS * ((sniff ? pulling(breath::SNIFF_EFFORT) : 0.0) - pull);
		through += dt / breath::NOSE_SECONDS * ((sniff ? nose.flow(pull) : 0.0) - through); // the soft palate shuts it
		if (!sniff && through < breath::STILL)
			through = 0.0;
		return pressure;
	}

	void Lungs::spend(double flow)
	{
		if (sniffing())
		{
			cheeks = std::max(0.0, cheeks - flow * dt);
			flow = 0.0;
		}
		else
		{
			if (breathingIn)
				drawing += dt / breath::HABIT_SECONDS * (std::max(-flow, breath::LEAST_FLOW) - drawing);
			else
				spending += dt / breath::HABIT_SECONDS * (std::max(flow, breath::LEAST_FLOW) - spending);
			if (cheeks < breath::CHEEKS)
			{
				const double filling = breath::CHEEKS / breath::CHEEK_SECONDS;
				cheeks += filling * dt;
				flow += filling;
			}
		}
		if (habit != EndlessBreath)
			volume = std::clamp(volume - (flow - through) * dt, 0.0, capacity);
	}

	void Lungs::rest()
	{
		breathingIn = asked = false;
		pressure = pull = through = 0.0;
		cheeks = breath::CHEEKS;
		if (air() < breath::FULL)
			volume += gasp(pulling(breath::REST_EFFORT)) * dt;
	}
}
