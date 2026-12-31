// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Musician.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/player/ChestMuscles.h"
#include "core/player/Lungs.h"
#include "core/player/Physiques.hpp"
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	namespace
	{
		// How full a quiet breath is, 1 when it has just been drawn: down over the first `out` of its time, then up again.
		double quiet(double turn, double out)
		{
			return 0.5 + 0.5 * std::cos(PI * (turn < out ? turn / out : 1.0 + (turn - out) / (1.0 - out)));
		}
	}

	void Musician::arrive()
	{
		people = {};
		shown = {};
	}

	void Musician::live(double elapsed, int person, bool blows, bool endless)
	{
		if (!blows && std::none_of(people.begin(), people.end(), [](const Person &one) { return one.chest.blown; }))
			return arrive();
		person = std::clamp(person, 0, SINGER_COUNT - 1);
		for (std::size_t singer = 0; singer < people.size(); ++singer)
		{
			auto &one = people[singer];
			auto &chest = one.chest;
			one.full = breath::FULL * (1.0 - vocal::CHOIR_BREATH_STAGGER * static_cast<double>(singer));
			if (!std::exchange(chest.drawing, false))
				chest.draws = nullptr; // the note in which they breathed in is over
			if (chest.person < 0) // here they are, ready to play
			{
				chest.person = person;
				chest.volume = one.full * physique::PEOPLE[person].vitalCapacity;
				one.rested = true;
			}
			one.blowing = std::exchange(chest.blown, false);
			if (one.blowing)
			{
				one.breath.stop();
				one.rested = one.inhaling = false;
				one.since = one.turn = 0.0;
			}
			else if (!endless)
				one.rest(elapsed);
			else
			{
				one.inhaling = false;
				chest.volume = one.full * physique::PEOPLE[chest.person].vitalCapacity;
			}
		}
		const auto &first = people.front();
		const double air = first.chest.volume / physique::PEOPLE[first.chest.person].vitalCapacity;
		shown = {blows ? static_cast<float>(air) : -1.0f, first.chest.draws != nullptr || first.inhaling, first.blowing, endless};
	}

	void Musician::Person::rest(double elapsed)
	{
		const auto &physique = physique::PEOPLE[chest.person];
		const double capacity = physique.vitalCapacity, most = full * capacity, tide = breath::TIDE * capacity;
		since += elapsed;
		if (since < breath::NOTICED) // two notes that follow each other are one phrase
			return;
		if (!rested)
		{
			if (!breath.going() && !inhaling && chest.volume < most - tide)
			{
				ChestMuscles muscles;
				muscles.tune(physique);
				const double fastest = Lungs::gasp(breath::INTAKE_EFFORT * muscles.inwards(chest.volume / capacity)) / Inhalation::PEAK, wanted = most - chest.volume;
				breath.begin(wanted, std::max(breath::QUICKEST, wanted / fastest));
			}
			inhaling = breath.going();
			chest.volume = std::min(chest.volume + breath.next(elapsed) * elapsed, breath::DEEPEST * capacity);
			rested = !inhaling;
			turn = 0.0;
			return;
		}
		// Out, then in: the breath of somebody who waits.
		const double out = breath::REST_OUT / (breath::REST_OUT + breath::REST_IN), before = quiet(turn, out);
		turn = std::fmod(turn + elapsed / (breath::REST_OUT + breath::REST_IN), 1.0);
		inhaling = turn > out;
		chest.volume = std::clamp(chest.volume + tide * (quiet(turn, out) - before), 0.0, most);
	}
}
