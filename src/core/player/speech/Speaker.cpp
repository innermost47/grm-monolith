// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Speaker.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/speech/MouthStrokes.h"
#include "core/player/speech/People.hpp"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/voice/Teeth.h"

namespace instrument
{
	namespace
	{
		// As a voice begins, of the gap of someone at ease: whoever sings softly brings the folds that near, whoever presses them has no need to (estimate).
		constexpr double FIRMEST = 0.45;
		constexpr double HARDEST = 0.8, LEANS = 14.0; // of the breath, more behind a consonant; ms, how soon (estimates)
		constexpr int WHERE_TUBE_ENDS = 10; // slices: over the folds it is always narrow
		// As on the P of a didgeridoo: behind a mouth that is shut the belly loads the breath, unheard, and what opens lets all of it go. Estimates.
		constexpr double KICK = 1.2, LOADS = 14.0, UNLOADS = 75.0; // of the breath, ms, ms
		constexpr double HIGHEST = 1900.0, PLAIN = 1000.0, LEFT = 0.1; // Pa: whoever pushes hard has less left to add
		constexpr int SILENCE = 60, BARE = 35;					   // ms: after that, a bare vowel is struck too; for how long
		// The ribs of someone who sings low tremble (Sundberg, "Chest wall vibrations in singers", 1983): what beats in the windpipe crosses the lungs,
		// that stifle all that is high, and pushes a wall that weighs and holds. All of these, estimates.
		constexpr double WALL = 0.05, WALL_WEIGHT = 2.5, WALL_HZ = 55.0, WALL_LOSS = 0.5, LUNGS_HZ = 350.0, CROSSES = 0.5; // m^2, kg, Hz, of critical, Hz, of the pressure
		constexpr int TUBE = 5, TUBE_ENDS = 10, THROAT_ENDS = 25; // slices: the larynx, then the throat
		// Each millisecond: a mouth twice as long in 50 ms at the least. Faster, the air that a shut mouth holds is heard squirting (estimate).
		constexpr double GROWS = 1.014;
		// Sibilants can bring the lips forward without closing them (Toda et al., ICPhS 2003). Use the two tongue positions
		// already modelled and the same travel as rounded vowels. The muscle time is an estimate, as for the lips in Diction.
		const double ALVEOLAR = SpokenSounds::at(SpokenSounds::find("s")).place, POSTALVEOLAR = SpokenSounds::at(SpokenSounds::find("\xca\x83")).place;
		constexpr double LIP_TIME = 21.0; // ms
		constexpr double ROWS = 1.2; // octaves, from their own teeth to rows twice and more as near, or as far (estimate)
		constexpr double SHARP = 1.0;	// cm: wider, a place makes no jet for the teeth
		constexpr double FROM_TEETH[SINGER_COUNT] = {33.0, 30.0, 30.0}; // slices
	}

	void Speaker::start(int person, double sampleRate, OrganNetwork &shared)
	{
		who = std::clamp(person, 0, SINGER_COUNT - 1);
		steps = AirTube::steps(sampleRate);
		rate = steps * sampleRate;
		clock = pushed = passed = nerveStep = 0.0;
		nerve = leans = 1.0;
		leaning = leansStep = loaded = lipTravel = 0.0;
		grown = 0.0; // born with the length that is asked first
		ribs = heaves = tissue[0] = tissue[1] = 0.0;
		ringing = flesh.chest;
		quiet = SILENCE;
		kicks = 0;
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

	void Speaker::speaks(const SpeechManner &how)
	{
		manner = how;
		nerves.calm(how.tremble);
		diction.speaks(how);
	}

	void Speaker::sing(const ThroatHold &hold, double mouth)
	{
		held = hold;
		held.flesh = flesh;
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
		const int said = diction.sound();
		const double share = 1.0 / LEANS, goal = said >= 0 && !SpokenSounds::at(said).vowel ? HARDEST * manner.push : 0.0;
		leaning += share * (goal - leaning);
		if (said >= 0 && SpokenSounds::at(said).vowel && quiet >= SILENCE)
			kicks = BARE;
		quiet = said >= 0 ? 0 : std::min(SILENCE, quiet + 1);
		kicks = std::max(0, kicks - 1);
		const bool loads = kicks > 0 || (said >= 0 && !SpokenSounds::at(said).vowel && !SpokenSounds::at(said).nose && SpokenSounds::at(said).area == 0.0);
		loaded += ((loads ? 1.0 : 0.0) - loaded) / (loads ? LOADS : UNLOADS);
		leansStep = (share * (1.0 + leaning + KICK * manner.attack * loaded * std::clamp((HIGHEST - pushed) / PLAIN, LEFT, 1.0) - leans)) / (0.001 * rate);
		grown = grown > 0.0 ? grown * std::clamp(length / grown, 1.0 / GROWS, GROWS) : length;
		const auto &build = people::BUILDS[who];
		auto gesture = Mouth::pouting(order->organs);
		double travel = 0.0;
		if (said >= 0 && SpokenSounds::at(said).teeth)
		{
			const double front = people::sliceOf(who, ALVEOLAR).place, back = people::sliceOf(who, POSTALVEOLAR).place;
			const auto &tip = order->strokes[ShutTip];
			travel = tip.amount * (std::clamp((front - tip.place) / (front - back), 0.0, 1.0) - gesture.push);
		}
		lipTravel += (travel - lipTravel) / LIP_TIME;
		gesture.push = std::clamp(gesture.push + lipTravel, 0.0, 1.0);
		opened = opener.open(build, gesture, held.hz * grown);
		auto mouth = Mouth::airway(build, opened);
		mouth.step *= grown;
		mouth.velum *= grown;
		for (int i = 0; i < THROAT_ENDS; ++i)
		{
			const double tube = i < TUBE ? 1.0 : std::max(0.0, 1.0 - static_cast<double>(i - TUBE) / (TUBE_ENDS - TUBE));
			const double wide = i < TUBE ? 0.0 : std::sin(PI * (i - TUBE) / (THROAT_ENDS - TUBE));
			mouth.area[i] *= std::pow(flesh.larynx, 2.0 * tube) * std::pow(flesh.throat, 2.0 * wide * wide);
		}
		air.soften(flesh.softness);
		if (order->room > 0.0)
			for (int i = WHERE_TUBE_ENDS; i < AIRWAY_SECTIONS; ++i) // without a corner where flesh stops short
				mouth.area[i] = std::cbrt(mouth.area[i] * mouth.area[i] * mouth.area[i] + order->room * order->room * order->room);
		Teeth::put(mouth, people::TEETH[who] * std::exp2(ROWS * (1.0 - 2.0 * manner.teeth)), opened.jaw);
		double front = 0.0; // how much of a narrowing is where its jet meets the teeth
		// A lip against the upper teeth makes its own edge. Only an upstream jet depends on the gap between the rows.
		for (std::size_t i = 0; i < order->strokes.size(); ++i)
		{
			const auto &s = order->strokes[i];
			if (i != ShutLips && s.amount > 0.0 && s.place > FROM_TEETH[who] && s.width < SHARP)
				front = std::max(front, s.amount);
		}
		MouthStrokes::put(mouth, order->strokes);
		air.shape(mouth, Mouth::velarOpening(who, opened), 1.0 + (order->obstacle - 1.0) * (1.0 - front * (1.0 - Teeth::struck(opened.jaw))), order->piston);
		air.flutter(order->flutter);
		air.sides(order->sides);
		auto hold = held;
		hold.gap = order->gap * std::clamp(nerves.grip(), 0.5, 1.5);
		hold.unlike += nerves.unlike();
		throat.sing(hold);
	}

	// Pa, a metre away, from the ribs.
	double Speaker::chest()
	{
		const double dt = 1.0 / rate, slow = 2.0 * PI * LUNGS_HZ * dt, round = 2.0 * PI * WALL_HZ;
		ringing += 20.0 * dt * (flesh.chest - ringing);
		tissue[0] += slow * (throat.below() - tissue[0]);
		tissue[1] += slow * (tissue[0] - tissue[1]);
		const double pulled = CROSSES * tissue[1] * WALL / WALL_WEIGHT - 2.0 * WALL_LOSS * round * heaves - round * round * ribs;
		heaves += dt * pulled;
		ribs += dt * heaves;
		return ringing * anatomy::AIR_DENSITY * WALL * pulled / (4.0 * PI);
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
			leans += leansStep;
			const double flow = throat.pass(air.above(), air.impedance(), bend, pushed > 0.0 ? pushed * nerves.breath() * leans : pushed, nerve, inhaling);
			passed += flow / steps;
			decimator.push(air.next(flow) + chest());
		}
		return decimator.out();
	}
}
