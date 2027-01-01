// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Speaker.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/Mouth.h"
#include "core/player/Physiques.hpp"
#include "core/player/speech/MouthStrokes.h"
#include "core/player/speech/People.hpp"
#include "core/player/voice/Teeth.h"

namespace instrument
{
	namespace
	{
		// As a voice begins, of the gap of someone at ease: whoever sings softly brings the folds that near, whoever presses them has no need to (estimate).
		constexpr double FIRMEST = 0.45;
		constexpr double SHARP = 1.0;	// cm: wider, a place makes no jet for the teeth
		constexpr double FROM_TEETH[SINGER_COUNT] = {33.0, 30.0, 30.0}; // slices
	}

	void Speaker::start(int person, double sampleRate, OrganNetwork &shared)
	{
		who = std::clamp(person, 0, SINGER_COUNT - 1);
		steps = AirTube::steps(sampleRate);
		rate = steps * sampleRate;
		clock = pushed = passed = nerveStep = 0.0;
		nerve = 1.0;
		nerves.start(people::UNSURE[who]);
		diction.start(who, shared);
		const auto beside = Mouth::pockets(who, people::BUILDS[who]);
		opener.start(beside);
		throat.start(who, rate);
		air.start(who, beside, rate);
		decimator.start(steps);
		rest = {};
		order = &rest;
	}

	void Speaker::sing(const ThroatHold &hold, double mouth)
	{
		held = hold;
		held.leak += people::CHINKS[who] * std::min(2.0, std::sqrt(hold.gap));
		held.firm = std::min(1.0, FIRMEST / std::max(hold.gap, FIRMEST));
		held.gap *= people::EASY_GAPS[who];
		length = mouth;
		if (order == &rest) // the threshold is asked before the first sample
			throat.sing(held);
	}

	// Once a millisecond: what the muscles are told.
	void Speaker::command()
	{
		nerves.next();
		nerveStep = (nerves.pitch() - nerve) / (0.001 * rate);
		order = &diction.next({held.gap, pushed, held.leak, physique::PEOPLE[who].folds.length * held.size});
		const auto &build = people::BUILDS[who];
		opened = opener.open(build, Mouth::pouting(order->organs), held.hz * length);
		auto mouth = Mouth::airway(build, opened);
		mouth.step *= length;
		mouth.velum *= length;
		Teeth::put(mouth, people::TEETH[who], opened.jaw);
		double front = 0.0; // how much of a narrowing is where its jet meets the teeth
		for (const auto &s : order->strokes)
			if (s.amount > 0.0 && s.place > FROM_TEETH[who] && s.width < SHARP)
				front = std::max(front, s.amount);
		MouthStrokes::put(mouth, order->strokes);
		air.shape(mouth, Mouth::velarOpening(who, opened), 1.0 + (order->obstacle - 1.0) * (1.0 - front * (1.0 - Teeth::struck(opened.jaw))), order->piston);
		air.flutter(order->flutter);
		auto hold = held;
		hold.gap = order->gap * std::clamp(nerves.grip(), 0.5, 1.5);
		hold.unlike += nerves.unlike();
		throat.sing(hold);
	}

	double Speaker::next(double bend, double push, bool inhaling)
	{
		const double slope = (push - pushed) / steps;
		passed = 0.0;
		for (int n = 0; n < steps; ++n)
		{
			if (clock <= 0.0)
			{
				command();
				clock += 0.001 * rate;
			}
			clock -= 1.0;
			pushed += slope;
			nerve += nerveStep;
			const double flow = throat.pass(air.above(), air.impedance(), bend, pushed > 0.0 ? pushed * nerves.breath() : pushed, nerve, inhaling);
			passed += flow / steps;
			decimator.push(air.next(flow));
		}
		return decimator.out();
	}
}
