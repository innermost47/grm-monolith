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
		wanted = pressure = through = 0.0;
		mouthful = cheeks = physique.mouthful;
		throat = 0.0;
		breathingIn = asked = false;
	}

	void Lungs::aim(double target)
	{
		wanted = target;
		if (pressure == 0.0)
			pressure = target;
	}

	void Lungs::hurry() { breathingIn = breathingIn && air() < breath::ENOUGH; }

	void Lungs::sniff(bool wanted)
	{
		asked = asked || (wanted && !asking);
		asking = wanted;
	}

	double Lungs::pulling(double effort) const { return effort * muscles.inwards(air()); }

	double Lungs::gasp(double pull) { return breath::GASP_FLOW * std::sqrt(pull / breath::GASP_PULL); }

	double Lungs::easiest() const
	{
		const double pull = pulling(byNose() ? breath::SNIFF_EFFORT : breath::INTAKE_EFFORT);
		return byNose() ? nose.flow(pull) : gasp(pull);
	}

	double Lungs::room() const
	{
		if (cheeked && (aside || byNose()))
			return std::clamp(cheeks / spending, breath::SHORTEST, breath::LONGEST_SNIFF);
		return timed ? beat : breath::LONGEST;
	}

	// The air wanted back sets how long the breath lasts, at a speed the diaphragm gives without strain; the time there is
	// for it, how much of that air comes. Each breath is then a little deeper or shallower than meant.
	void Lungs::plan(double wantedBack)
	{
		const double most = easiest() / Inhalation::PEAK, longest = room();
		seconds = std::min(longest, haste * std::max(breath::QUICKEST, wantedBack / most));
		litres = std::clamp(depth * std::min(wantedBack, most * seconds), 0.0, breath::DEEPEST * capacity - volume);
	}

	void Lungs::inhale()
	{
		breathingIn = true;
		breathIn.begin(litres, seconds);
		depth = std::clamp(1.0 + breath::DEPTH_VARIES * depths.next(), 0.4, 1.6);
		haste = std::clamp(1.0 + breath::TIME_VARIES * times.next(), 0.6, 1.4);
	}

	// The air chooses the bar line, or the beat, the next breath ends on: the last one reached with the note still held and
	// that a breath can make up for, without ever living on less than a reserve. Blowing harder empties the lungs and the
	// cheeks faster: the breaths come closer together.
	void Lungs::count(const BarClock &clock)
	{
		timed = habit == CircularBreath && clock.seconds > 0.0;
		if (!timed)
			return;
		beat = clock.seconds / clock.beats;
		const double spare = volume - capacity * muscles.needed(wanted / breath::SUSTAINED);
		const double time = room();
		const double back = time * (easiest() / Inhalation::PEAK - (cheeked ? spending : 0.0)); // the cheeks are filled again
		const double kept = breath::SNIFF_UNDER * capacity;
		const double missing = breath::FULL * capacity - volume;
		const double half = std::fmod(clock.beats, 2.0) == 0.0 ? 0.5 : 1.0; // three beats have no middle one
		for (const double phrase : {2.0, 1.0, half, 1.0 / clock.beats})
		{
			const double phrases = clock.bars / phrase;
			wait = clock.seconds * phrase * (1.0 - (phrases - std::floor(phrases)));
			if (const double gone = wait * spending; gone <= spare && volume - gone + back >= kept)
				break;
		}
		if (!breathingIn)
			plan(missing);
	}

	// A breath in time ends as the bar begins, so it starts as early as it is long.
	bool Lungs::due() const
	{
		return timed && breath::FULL * capacity - volume > breath::SPENT * capacity && wait <= seconds + (cheeked ? 0.0 : breath::CLOSING_SECONDS);
	}

	double Lungs::push(bool ready)
	{
		wait -= dt;
		const bool endless = habit == EndlessBreath;
		const double held = endless ? wanted : std::min(wanted, breath::SUSTAINED * muscles.outwards(air()));
		if (breathingIn)
			breathingIn = breathIn.going();
		else if (asked)
		{
			aside = true;
			plan(capacity); // all that comes
			inhale();
		}
		else if (!endless)
		{
			const bool inTime = due();
			if (inTime || (byNose() && cheeked ? !timed && air() < breath::SNIFF_UNDER : held < breath::GIVES_UP * wanted))
			{
				aside = false;
				if (!inTime)
					plan((byNose() ? breath::FULL : breath::CATCH) * capacity - volume);
				inhale();
			}
		}
		asked = false;
		const double speed = breathingIn ? breathIn.next(dt) : 0.0;
		const bool sniffs = sniffing();
		drawnIn = sniffs || !breathingIn ? 0.0 : std::min(speed, gasp(pulling(breath::HARDEST)));
		double target = ready ? held : 0.0;
		if (sniffs)
			target = breath::CHEEK_PUSH * wanted;
		else if (breathingIn)
		{
			if (throat == 0.0)
				throat = easiest() / std::sqrt(pulling(byNose() ? breath::SNIFF_EFFORT : breath::INTAKE_EFFORT));
			target = -std::min(speed * speed / (throat * throat), pulling(breath::HARDEST));
		}
		pressure += dt / breath::PUSH_SECONDS * (target - pressure);
		through += dt / breath::NOSE_SECONDS * ((sniffs ? std::min(speed, nose.flow(pulling(1.0))) : 0.0) - through);
		if (!sniffs && through < breath::STILL)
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
			{
				if (throat > 0.0 && pressure < -breath::FELT) // what their own way in lets through
					throat += dt / breath::HABIT_SECONDS * (std::max(-flow, breath::LEAST_FLOW) / std::sqrt(-pressure) - throat);
			}
			else
				spending += dt / breath::HABIT_SECONDS * (std::max(flow, breath::LEAST_FLOW) - spending);
			if (cheeks < mouthful)
			{
				const double filling = mouthful / breath::CHEEK_SECONDS;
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
		pressure = through = 0.0;
		cheeks = mouthful;
		if (air() < breath::FULL)
			volume += gasp(pulling(breath::REST_EFFORT)) * dt;
	}
}
