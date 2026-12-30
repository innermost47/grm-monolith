// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/FeelMirror.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/feel/FigureEar.h"
#include "core/feel/FigureLaw.h"
#include "core/feel/GaitEar.h"
#include "core/feel/PocketEar.h"
#include "core/feel/PulseEar.h"
#include "core/feel/answer/ExchangeConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double JUMP = 0.1, ON_TIME = 1.0e-3; // quarters
		constexpr double RECENT = 1.0;				   // seconds: somebody plays

		bool isWhole(double value) { return std::abs(value - std::round(value)) < ON_TIME; }
	}

	void FeelMirror::reset()
	{
		for (auto &trail : trails)
			trail.clear();
		for (auto &stop : stops)
			stop.reset();
		for (auto &echo : echoes)
			echo.reset();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			forget(t);
		exchange.reset();
		heardMe = -1.0;
		settled.fill(false);
		shift = origin = 0.0;
		anchored = false;
		bar = -1;
	}

	void FeelMirror::forget(int track)
	{
		if (exchange.current().track == track)
			letGo(-1.0);
		floors[static_cast<std::size_t>(track)].store(Floor::Shared, std::memory_order_relaxed);
		holds[static_cast<std::size_t>(track)].reset();
		hushes[static_cast<std::size_t>(track)] = {};
		speeds[static_cast<std::size_t>(track)] = {};
		halves[static_cast<std::size_t>(track)] = {};
		gaits[static_cast<std::size_t>(track)].store(0, std::memory_order_relaxed);
		shown[static_cast<std::size_t>(track)].store(FigureHold::NOBODY, std::memory_order_relaxed);
	}

	void FeelMirror::begin(const TransportState &transport, double expected)
	{
		if (expected >= 0.0 && std::abs(transport.ppq - expected) > JUMP)
			shift += expected - transport.ppq; // the hands did not jump with the song
		const double length = transport.grid.barQuarters(), start = transport.barOrigin + shift;
		const bool sameBars = grid.meter == transport.grid.meter && grid.triplets == transport.grid.triplets;
		grid = transport.grid;
		if (anchored && sameBars && isWhole((start - origin) / length))
			return;
		if (anchored)
		{
			for (auto &trail : trails) // their places are no longer those of the bar
				trail.clear();
			if (exchange.current().going()) // nor is that of an answer
				letGo(inTime(transport.ppq));
			if (!sameBars)
				for (int t = 0; t < SEQ_TRACKS; ++t)
					forget(t);
		}
		origin = start;
		anchored = true;
		bar = -1;
	}

	void FeelMirror::strike(int source, double at, double quarter, float strength)
	{
		const int input = source - SEQ_TRACKS;
		bool doubtful = input >= 0 && isHand(source) && echoes[static_cast<std::size_t>(input)].heard(at);
		if (input >= 0 && isHand(source) && answer(quarter) != nullptr && heardMe >= 0.0 && at - heardMe < mirror::ECHO)
			doubtful = true; // the answer itself, in his microphone: he is not back yet
		trails[static_cast<std::size_t>(source)].add(inTime(quarter), strength, doubtful);
		if (isHand(source) && !doubtful)
			stops[static_cast<std::size_t>(source)].struck(at);
	}

	int FeelMirror::leaderOf(int track, const Ensemble &company)
	{
		const unsigned with = company.hands[static_cast<std::size_t>(track)] & company.listening;
		for (int t = 0; t < track; ++t)
			if ((with >> t & 1u) != 0)
				return t;
		return track;
	}

	bool FeelMirror::leads(int source, int track, const Ensemble &company) const
	{
		if (isHand(source))
			return !company.owns(track, source);
		const int its = source - HANDS;
		return !company.owns(track, its) && (company.listening & company.drums & 1u << its) == 0;
	}

	bool FeelMirror::plays(int source, double since) const
	{
		const auto &trail = trails[static_cast<std::size_t>(source)];
		return trail.any() && trail.latest().quarter >= since;
	}

	long long FeelMirror::cellOf(double quarter) const { return std::llround((inTime(quarter) - origin) * RhythmFigure::PER_QUARTER); }

	double FeelMirror::untilBar(double quarter) const
	{
		const double length = grid.barQuarters(), bars = (inTime(quarter) - origin) / length;
		return (std::floor(bars + 1.0e-9) + 1.0 - bars) * length;
	}

	void FeelMirror::turn(double quarter, double secondsPerQuarter, const Ensemble &company)
	{
		const double length = grid.barQuarters();
		const auto now = static_cast<long long>(std::floor((inTime(quarter) - origin) / length + 1.0e-9));
		if (std::exchange(bar, now) == now)
			return;
		const double end = origin + static_cast<double>(now) * length;
		for (int s = 0; s < SOURCES; ++s)
		{
			const auto i = static_cast<std::size_t>(s);
			readings[i] = {};
			if (!plays(s, end - length - ON_TIME))
				continue;
			pockets[i] = PocketEar::listen(trails[i], grid, origin, end, secondsPerQuarter, 0.0);
			readings[i] = FigureEar::listen(trails[i], grid, origin, end, secondsPerQuarter, pockets[i]);
		}
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if ((company.listening >> t & 1u) == 0 || leaderOf(t, company) != t)
				continue;
			auto &hold = holds[static_cast<std::size_t>(t)];
			bool handsPlay = false;
			int surest = FigureHold::NOBODY;
			double best = 0.0;
			for (int s = 0; s < SOURCES; ++s)
			{
				if (s == HANDS && (surest != FigureHold::NOBODY || handsPlay))
					break; // hands first
				if (!leads(s, t, company))
					continue;
				handsPlay |= isHand(s) && plays(s, end - 2.0 * length);
				const auto &heard = readings[static_cast<std::size_t>(s)];
				const double sure = heard.sure + (s == hold.source() ? mirror::LOYAL : 0.0);
				if (heard.sure >= mirror::ENTER && sure > best)
				{
					best = sure;
					surest = s;
				}
			}
			double agreement = -1.0;
			if (const int its = hold.source(); its != FigureHold::NOBODY && leads(its, t, company))
				agreement = FigureEar::agrees(hold.figure(), trails[static_cast<std::size_t>(its)], grid, origin, end, secondsPerQuarter, pockets[static_cast<std::size_t>(its)]);
			hold.turn(surest == FigureHold::NOBODY ? HeardFigure{} : readings[static_cast<std::size_t>(surest)], surest, agreement);
			const int whose = busiest(t, end - 2.0 * length, end, company);
			speeds[static_cast<std::size_t>(t)].turn(whose == FigureHold::NOBODY ? GaitEar::SILENT : GaitEar::listen(trails[static_cast<std::size_t>(whose)], length, end, secondsPerQuarter));
		}
		for (int t = 0; t < SEQ_TRACKS; ++t)
			gaits[static_cast<std::size_t>(t)].store((company.listening >> t & 1u) != 0 && company.shares[static_cast<std::size_t>(t)] > 0.0 ? speeds[static_cast<std::size_t>(leaderOf(t, company))].gait() : 0, std::memory_order_relaxed);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			shown[static_cast<std::size_t>(t)].store((company.listening >> t & 1u) != 0 && company.shares[static_cast<std::size_t>(t)] > 0.0 ? holdOf(t, company).source() : FigureHold::NOBODY, std::memory_order_relaxed);
	}

	bool FeelMirror::hush(int track, double at, double quarter, double secondsPerQuarter, const Ensemble &company)
	{
		for (int s = 0; s < HANDS; ++s)
			if (leads(s, track, company) && stops[static_cast<std::size_t>(s)].any() && at - stops[static_cast<std::size_t>(s)].last() < RECENT && !stops[static_cast<std::size_t>(s)].stopped())
				return false; // another one goes on
		double struck = 0.0;
		for (int s = 0; s < HANDS; ++s)
			if (leads(s, track, company) && stops[static_cast<std::size_t>(s)].any())
				struck = std::max(struck, stops[static_cast<std::size_t>(s)].last());
		const double length = grid.barQuarters(), now = inTime(quarter), last = now - (at - struck) / secondsPerQuarter;
		// He stopped at the end of a bar, and the first beat has gone by: they were there, they only fade.
		const double back = origin + (std::floor((last + 0.25 - origin) / length) + 1.0) * length;
		hushes[static_cast<std::size_t>(track)] = {now, std::max(now, back), struck, mirror::THREAD};
		return true;
	}

	double FeelMirror::opennessOf(int track, const Ensemble &company)
	{
		double open = 0.0;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (company.owns(track, t) && (company.listening >> t & 1u) != 0 && company.answersAlone(t))
				open = std::max(open, company.answers[static_cast<std::size_t>(t)]);
		return open;
	}

	void FeelMirror::letGo(double now)
	{
		for (auto &hush : hushes)
			hush.until = std::min(hush.until, now);
		exchange.drop();
	}

	// Those who have just been silenced weigh what they heard, and one of them may answer. The others leave him the floor.
	void FeelMirror::converse(double at, double now, double secondsPerQuarter, unsigned stopping, unsigned silenced, const Ensemble &company)
	{
		int asking = Exchange::NOBODY;
		for (int s = 0; s < HANDS; ++s)
			if ((stopping >> s & 1u) != 0 && (asking == Exchange::NOBODY || stops[static_cast<std::size_t>(s)].last() > stops[static_cast<std::size_t>(asking)].last()))
				asking = s;
		exchange.drop();
		if (exchange.listen(trails[static_cast<std::size_t>(asking)], grid, origin, now, secondsPerQuarter))
			for (int t = 0; t < SEQ_TRACKS; ++t)
				if ((silenced >> t & 1u) != 0 && leads(asking, t, company))
					exchange.weigh({t, company.energy[static_cast<std::size_t>(t)], opennessOf(t, company), pulse(t, now - shift, secondsPerQuarter, company)});
		if (!exchange.answers(asking))
			return;
		asks.store(asking, std::memory_order_relaxed);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if ((silenced >> t & 1u) != 0)
				hushes[static_cast<std::size_t>(t)].until = std::max(hushes[static_cast<std::size_t>(t)].until, exchange.current().until);
	}

	void FeelMirror::tell(double now, const Ensemble &company)
	{
		const auto &its = exchange.current();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			floors[static_cast<std::size_t>(t)].store(!its.going() || (company.listening >> t & 1u) == 0 || !company.owns(its.track, t) ? Floor::Shared : now <= its.end + mirror::AFTER ? Floor::Answers : Floor::Leaves, std::memory_order_relaxed);
	}

	void FeelMirror::step(double dt, double at, double quarter, double secondsPerQuarter, unsigned held, const Ensemble &company)
	{
		unsigned stopping = 0;
		for (int s = 0; s < HANDS; ++s)
		{
			auto &stop = stops[static_cast<std::size_t>(s)];
			if (s < SEQ_TRACKS)
				stop.hold(at, (held >> s & 1u) != 0);
			stopping |= stop.stops(at, exchange.installed() ? exchange::SHORT : mirror::PHRASE) ? 1u << s : 0u;
		}
		const double now = inTime(quarter);
		if (exchange.current().going() && ((company.listening >> exchange.current().track & 1u) == 0 || leaderOf(exchange.current().track, company) != exchange.current().track || opennessOf(exchange.current().track, company) <= 0.0))
			letGo(now); // stopped, silenced, or its knob turned right down
		unsigned silenced = 0;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if ((company.listening >> t & 1u) == 0 || leaderOf(t, company) != t)
				continue;
			for (int s = 0; s < HANDS && stopping != 0; ++s)
				if ((stopping >> s & 1u) != 0 && leads(s, t, company) && company.energy[static_cast<std::size_t>(t)] >= mirror::ENERGY)
				{
					silenced |= hush(t, at, quarter, secondsPerQuarter, company) ? 1u << t : 0u;
					break;
				}
			auto &hush = hushes[static_cast<std::size_t>(t)];
			if (hush.depth <= 0.0)
				continue;
			bool again = false, playing = false;
			for (int s = 0; s < HANDS; ++s)
				if (const auto &stop = stops[static_cast<std::size_t>(s)]; leads(s, t, company) && stop.any())
				{
					again |= stop.last() > hush.struck + ON_TIME;
					playing |= stop.last() > hush.struck + ON_TIME && at - stop.last() < RECENT;
				}
			if (now < hush.until)
			{
				if (!again)
					continue;
				hush.until = now; // he is back: so are they
				hush.depth = mirror::JOINS;
				if (exchange.current().track == t)
					exchange.returned();
			}
			else if (exchange.current().track == t)
				exchange.ignored();
			hush.depth *= std::exp(-dt / (playing ? mirror::TOGETHER : mirror::ALONE));
			if (hush.depth < ON_TIME)
				hush = {};
		}
		if (silenced != 0)
			converse(at, now, secondsPerQuarter, stopping, silenced, company);
		tell(now, company);
	}

	bool FeelMirror::quiet(int track, double quarter, const Ensemble &company) const
	{
		const auto &hush = hushes[static_cast<std::size_t>(leaderOf(track, company))];
		return company.shares[static_cast<std::size_t>(track)] > 0.0 && hush.depth > 0.0 && inTime(quarter) < hush.until - ON_TIME;
	}

	double FeelMirror::figureLean(int track, double quarter, const Ensemble &company) const
	{
		const auto &hold = holdOf(track, company);
		if (settled[static_cast<std::size_t>(track)])
			return 0.0;
		if (gait(track) < 0 && halves[static_cast<std::size_t>(track)].recedes(quarter))
			return -std::min(1.0, company.shares[static_cast<std::size_t>(track)]) * mirror::RECEDES;
		const double share = company.shares[static_cast<std::size_t>(track)] * hold.weight();
		if (share <= 0.0 || hold.source() == FigureHold::NOBODY)
			return 0.0;
		const double odds = share * FigureLaw::odds(FigureLaw::pull(hold.figure().at(cellOf(quarter))));
		return isWhole((inTime(quarter) - origin) / grid.barQuarters()) ? std::max(0.0, odds) : odds; // the first beat stays where everybody meets
	}

	double FeelMirror::lean(int track, double quarter, double secondsPerQuarter, const Ensemble &company) const
	{
		const double share = company.shares[static_cast<std::size_t>(track)];
		if (share <= 0.0)
			return 0.0;
		if (quiet(track, quarter, company))
			return SILENT;
		double odds = figureLean(track, quarter, company) - std::min(1.0, share) * hushes[static_cast<std::size_t>(leaderOf(track, company))].depth;
		const double inBar = inTime(quarter) - origin, step = inBar / grid.quarters();
		if (!isWhole(step))
			return odds;
		const auto count = static_cast<long long>(grid.barSteps()), place = (std::llround(step) % count + count) % count;
		if (const int strength = grid.strength(static_cast<int>(place)); strength <= 1)
		{
			const auto now = pulse(track, quarter, secondsPerQuarter, company);
			odds += share * (strength == 0 ? mirror::FIRST_BEAT * now.clear : mirror::BEAT * now.running);
		}
		return odds;
	}

	int FeelMirror::busiest(int track, double since, double until, const Ensemble &company) const
	{
		int found = FigureHold::NOBODY, most = 0;
		for (int s = 0; s < HANDS; ++s)
		{
			if (!leads(s, track, company))
				continue;
			int strokes = 0;
			trails[static_cast<std::size_t>(s)].between(since, until, [&strokes](const FigureStroke &) { ++strokes; });
			if (strokes > most)
			{
				most = strokes;
				found = s;
			}
		}
		return found;
	}

	Pulse FeelMirror::pulse(int track, double quarter, double secondsPerQuarter, const Ensemble &company) const
	{
		const double now = inTime(quarter);
		const int whose = busiest(track, now - mirror::WINDOW, now, company);
		if (whose == FigureHold::NOBODY)
			return {};
		const auto &trail = trails[static_cast<std::size_t>(whose)];
		return PulseEar::listen(trail, grid, origin, now, secondsPerQuarter, PocketEar::listen(trail, grid, origin, now, secondsPerQuarter, 0.0));
	}

	double FeelMirror::later(int track, const Pulse &pulse, const Ensemble &company) const
	{
		const double share = company.shares[static_cast<std::size_t>(track)];
		return share * (mirror::EMPTIES * pulse.floating + mirror::STEADIES * pulse.running) + std::min(1.0, share) * hushes[static_cast<std::size_t>(leaderOf(track, company))].depth;
	}

	bool FeelMirror::letsRoll(int track, const Pulse &pulse, const Ensemble &company) const
	{
		return company.shares[static_cast<std::size_t>(track)] * std::max(pulse.floating, pulse.running) < mirror::NO_ROLL;
	}

	RhythmLean FeelMirror::seen(int track, double quarter, double quartersOfAStep, const Ensemble &company) const
	{
		RhythmLean lean;
		const auto &hold = holdOf(track, company);
		if (hold.source() == FigureHold::NOBODY)
			return lean;
		lean.figure = hold.figure();
		lean.weight = hold.weight();
		lean.first = lean.figure.place(cellOf(quarter));
		lean.cellsOfAStep = quartersOfAStep * RhythmFigure::PER_QUARTER;
		const auto own = company.shares[static_cast<std::size_t>(track)];
		for (int m = 0; m < NUM_MODULES; ++m)
			lean.shares[static_cast<std::size_t>(m)] = company.owns(track, m) ? company.shares[static_cast<std::size_t>(m)] : own;
		return lean;
	}
}
