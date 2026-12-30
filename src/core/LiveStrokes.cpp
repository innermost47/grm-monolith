// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LiveStrokes.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include "core/Drums.h"
#include "core/Groove.h"
#include "core/HeadSpots.h"
#include "core/LiveConstants.hpp"
#include "core/LiveEntry.h"
#include "core/LiveRhythm.h"
#include "core/MusicalScales.h"
#include "models/ExciterType.hpp"

namespace instrument
{
	namespace
	{
		constexpr double FAR = std::numeric_limits<double>::infinity();
		constexpr int DEFAULT_KEY = 60; // of a body that has one sound and a pattern that has not come yet
		constexpr int VARY_QUESTION = 40; // asked of chance

		std::uint64_t mix(std::uint64_t sum, std::uint64_t value) { return (sum ^ value) * 0x100000001B3ull; } // FNV-1a

		bool sameBars(const SequencerGrid &a, const SequencerGrid &b) { return a == b; }
	}

	bool LiveStrokes::drums(const Engine &engine, int module) { return Drums::playsStrokes(engine.body(module)); }

	void LiveStrokes::sync(double ppq)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			standing[static_cast<std::size_t>(t)] = {cue.pattern(t), data.places[static_cast<std::size_t>(t)].load(std::memory_order_relaxed), ppq};
	}

	bool LiveStrokes::locate(int t, double ppq, Place &place) const
	{
		place = {};
		place.pattern = cue.pattern(t);
		if (!place.pattern.valid())
			return false;
		place.grid = data.trackGrid(place.pattern);
		if (data.phrases.enabled(place.pattern))
		{
			place.phrase = phrases.taken(t, place.pattern);
			if (place.phrase == nullptr || place.phrase->drawnRoll())
				return false;
			place.position = place.phrase->fold(ppq - cue.origin(t));
			if (place.position < 0.0)
				return false;
			place.loop = place.phrase->looping() ? place.phrase->loopEnd : place.phrase->length;
			place.grid.bars = std::clamp(static_cast<int>(std::ceil(place.loop / place.grid.barQuarters() - 1.0e-6)), 1, place.grid.mostBars());
		}
		else
		{
			const auto &stands = standing[static_cast<std::size_t>(t)];
			const double since = ppq - stands.ppq;
			if (stands.pattern != place.pattern || stands.step < 0 || since < -place.grid.quarters())
				return false;
			place.loop = place.grid.sceneQuarters();
			place.position = std::fmod(stands.step * place.grid.quarters() + std::max(0.0, since), place.loop);
		}
		place.start = std::floor(place.position / place.grid.sceneQuarters()) * place.grid.sceneQuarters();
		return true;
	}

	unsigned LiveStrokes::hands(const Engine &engine, int module, const Place &place, double ppq) const
	{
		unsigned all = 1u << module;
		if (!drums(engine, module))
			return all;
		const unsigned musician = engine.handsOf(module);
		Place other;
		for (int m = module + 1; m < NUM_MODULES; ++m)
			if ((musician >> m & 1u) != 0 && drums(engine, m) && engine.addsStrokes(m) && locate(m, ppq, other) && sameBars(other.grid, place.grid) &&
				std::abs(other.position - place.position) < live::LEAST * place.grid.quarters())
				all |= 1u << m;
		return all;
	}

	void LiveStrokes::gather(const Engine &engine, int t, const Place &place, WrittenSheet &sheet) const
	{
		const bool struck = place::isModule(t) && drums(engine, t);
		const auto add = [&](double at, double end, int key, float velocity)
		{
			// Neither the open strings beside a melody nor a pad without a stroke are its line.
			if (!engine.strikes(t, key) && (!struck || Drums::answers(engine.body(t), key)))
				sheet.add({at, end, t, struck ? FIRST_PAD_KEY + Drums::padOf(key) : key, velocity});
		};
		if (place.phrase != nullptr)
		{
			const double step = place.grid.quarters(), limit = std::min<double>(place.grid.count(), place.limit());
			for (const auto &note : place.phrase->notes)
				if (const double at = (note.start - place.start) / step; at < limit && at + note.length / step > 0.0)
					add(at, at + note.length / step, note.note, note.velocity);
			return;
		}
		const auto &steps = data.steps(place.pattern);
		const int count = place.grid.count();
		for (int i = 0; i < count; ++i)
			if (const auto &step = steps[static_cast<std::size_t>(i)]; step.gate.load())
			{
				int end = i + 1;
				while (step.hold.load() && end < count && !steps[static_cast<std::size_t>(end)].gate.load())
					++end;
				add(i, end, step.note.load(), step.velocity.load());
			}
	}

	// Its strokes come sooner where the other one leaves room for them, or with it.
	void LiveStrokes::besides(Part &part, const Engine &engine, const Place &place, double ppq) const
	{
		const auto &rules = data.drawOf(place.pattern);
		const int other = rules.track.load();
		Place there;
		if (other == DrawRules::ALONE || other >= SEQ_TRACKS || (part.modules >> other & 1u) != 0 || !data.isAudible(other) || !locate(other, ppq, there))
			return;
		there.start = 0.0; // the whole of it, wherever it is
		there.grid.bars = there.grid.mostBars();
		if (there.phrase == nullptr)
			there.grid.bars = data.trackGrid(there.pattern).bars;
		WrittenSheet heard;
		gather(engine, other, there, heard);
		std::array<bool, SEQ_CAPACITY> struck{};
		const double step = place.grid.quarters(), length = place.grid.sceneQuarters();
		for (const auto &one : heard)
		{
			const double first = one.at * there.grid.quarters() - there.position + place.position - place.start;
			for (double at = first - std::floor(first / there.loop) * there.loop; at < length; at += there.loop)
				if (const auto i = static_cast<std::size_t>(std::lround(at / step)); i < struck.size())
					struck[i] = true;
		}
		for (auto &one : part.plan)
			one.rank = Groove::beside(one.rank, struck[static_cast<std::size_t>(std::min<long>(std::lround(one.at), SEQ_CAPACITY - 1))], rules.beside.load() == DrawAlong);
	}

	int LiveStrokes::keyOf(int module) const
	{
		const auto id = cue.pattern(module);
		if (data.phrases.enabled(id))
		{
			const auto *phrase = phrases.taken(module, id);
			return phrase != nullptr && !phrase->notes.empty() ? phrase->notes.front().note : DEFAULT_KEY;
		}
		const auto &steps = data.steps(id);
		const auto first = std::find_if(steps.begin(), steps.end(), [](const auto &step) { return step.gate.load(); });
		return first != steps.end() ? first->note.load() : DEFAULT_KEY;
	}

	int LiveStrokes::spotsOf(const Engine &engine, int leader, unsigned modules, Spots &spots) const
	{
		int count = 0, heads = 0;
		for (int m = leader; m < NUM_MODULES; ++m)
			heads += static_cast<int>(modules >> m & 1u);
		for (int m = leader; m < NUM_MODULES; ++m)
		{
			if ((modules >> m & 1u) == 0)
				continue;
			const int first = count;
			if (drums(engine, m))
				count += HeadSpots::of(engine.body(m), spots.data() + first);
			else // it has one sound, wherever it is struck
				spots[static_cast<std::size_t>(count++)] = {keyOf(m), 0.0, HeadSpots::ring(engine.body(m))};
			// From the deepest to the lightest, the wide heads come before the narrow ones (PlayerHands).
			int wider = 0;
			for (int other = leader; other < NUM_MODULES; ++other)
				if ((modules >> other & 1u) != 0 && other != m)
					wider += engine.body(other).size > engine.body(m).size || (engine.body(other).size == engine.body(m).size && other < m) ? 1 : 0;
			for (int i = first; i < count; ++i)
			{
				auto &spot = spots[static_cast<std::size_t>(i)];
				spot = {LiveRhythm::spotKey(m, spot.key), (wider + spot.landing) / heads, spot.ring};
			}
		}
		return count;
	}

	bool LiveStrokes::enters(const Engine &engine, int module) const
	{
		const auto id = cue.pattern(module);
		return engine.entersNext(module) && id.valid() && !engine.isBlank(id) && !data.phrases.notesLocked(id);
	}

	unsigned LiveStrokes::entering(const Engine &engine, int module) const
	{
		unsigned all = 1u << module;
		for (int m = module + 1; drums(engine, module) && m < NUM_MODULES; ++m)
			if ((engine.handsOf(module) >> m & 1u) != 0 && drums(engine, m) && enters(engine, m))
				all |= 1u << m;
		return all;
	}

	double LiveStrokes::enter(int leader, unsigned modules, Engine &engine, const TransportState &transport, double ppq, double secondsPerQuarter)
	{
		auto &entrance = entrances[static_cast<std::size_t>(leader)];
		auto grid = transport.grid;
		grid.bars = 1;
		const double bar = grid.barQuarters(), start = transport.barOrigin + std::floor((ppq - transport.barOrigin) / bar) * bar, step = (ppq - start) / grid.quarters();
		if (entrance.modules != modules || entrance.start != start || step < entrance.last - live::LEAST)
		{
			entrance.modules = modules;
			entrance.start = start;
			entrance.last = step;
			entrance.next = 0;
			double most = 0.0;
			for (int m = leader; m < NUM_MODULES; ++m)
				if ((modules >> m & 1u) != 0)
					most = std::max(most, engine.fullness(m));
			Spots spots;
			const int count = spotsOf(engine, leader, modules, spots);
			// The same song played again gives the same entry: its seed is the place where it starts.
			const SeededChance chance{mix(mix(0xCBF29CE484222325ull, static_cast<std::uint64_t>(std::llround(start * 960.0))), modules)};
			LiveEntry(grid, secondsPerQuarter * grid.quarters(), chance).plan(engine.heardBy(leader), start, ppq, most, spots.data(), count, entrance.plan);
		}
		auto &plan = entrance.plan;
		for (; entrance.next + 1 < plan.count && plan[entrance.next].at <= step; ++entrance.next) // the last one is for the bar that comes
		{
			const auto &one = plan[entrance.next];
			engine.addStroke(one.module, one.key, one.velocity);
			lifts[static_cast<std::size_t>(one.module)] = ppq + (one.until - step) * grid.quarters();
		}
		entrance.last = step;
		return std::min(start + bar - ppq, entrance.next + 1 < plan.count ? (plan[entrance.next].at - step) * grid.quarters() : FAR);
	}

	bool LiveStrokes::land(int leader, Engine &engine, double ppq, double quartersOfAStep)
	{
		auto &entrance = entrances[static_cast<std::size_t>(leader)];
		const unsigned modules = std::exchange(entrance.modules, 0u);
		if (modules == 0 || entrance.plan.count == 0)
			return false;
		const auto &one = entrance.plan[entrance.plan.count - 1];
		if (std::abs(ppq - entrance.start - one.at * quartersOfAStep) > live::LEAST * quartersOfAStep)
			return false; // the launch was taken back, or the song has jumped
		for (int m = leader; m < NUM_MODULES; ++m)
		{
			Place place;
			if ((modules >> m & 1u) == 0 || !locate(m, ppq, place))
				continue;
			WrittenSheet written;
			gather(engine, m, place, written);
			if (std::any_of(written.begin(), written.end(), [&](const WrittenStroke &w) { return std::abs(w.at - place.step()) < live::LEAST; }))
				return false;
		}
		engine.addStroke(one.module, one.key, one.velocity);
		lifts[static_cast<std::size_t>(one.module)] = ppq + (one.until - one.at) * quartersOfAStep;
		return true;
	}

	void LiveStrokes::prepare(Part &part, const Engine &engine, int leader, unsigned modules, const Place &place, double ppq, double secondsPerQuarter)
	{
		const int bar = static_cast<int>(place.position / place.grid.barQuarters());
		const bool same = part.modules == modules && part.pattern == place.pattern && part.grid == place.grid && part.start == place.start;
		if (same && part.bar == bar && part.phrase == place.phrase)
			return;
		if (!same)
		{
			// Going on from one stretch of a long roll to the next, its first beat is to be played; anywhere else, only what comes.
			const bool goesOn = part.modules == modules && part.pattern == place.pattern && place.start == part.start + part.grid.sceneQuarters();
			part.last = goesOn ? NOTHING : place.step() - 1.0e-3;
			if (part.pattern != place.pattern || part.modules != modules)
				part.idea = 0;
		}
		part.modules = modules;
		part.loop = place.loop;
		part.pattern = place.pattern;
		part.phrase = place.phrase;
		part.grid = place.grid;
		part.start = place.start;
		part.bar = bar;
		WrittenSheet written;
		Place there;
		for (int m = leader; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0 && (m == leader || locate(m, ppq, there)))
				gather(engine, m, m == leader ? place : there, written);
		std::sort(written.begin(), written.end(), [](const WrittenStroke &a, const WrittenStroke &b) { return a.at != b.at ? a.at < b.at : a.module != b.module ? a.module < b.module : a.key < b.key; });
		std::uint64_t score = 0xCBF29CE484222325ull;
		for (const auto &one : written)
			score = mix(mix(score, static_cast<std::uint64_t>(std::llround(one.at * 960.0))), static_cast<std::uint64_t>(LiveRhythm::spotKey(one.module, one.key)));
		score = mix(score, static_cast<std::uint64_t>(part.idea));
		if (same && score == part.score)
			return;
		part.score = score;
		part.plan.count = 0;
		part.next = 0;
		if (written.count == 0)
			return;
		const LiveRhythm rhythm(place.grid, place.limit(), secondsPerQuarter * place.grid.quarters(), SeededChance{score});
		if (!drums(engine, leader) && engine.pitched(leader, written.strokes[0].key))
		{
			const int exciter = engine.body(leader).exciter;
			if ((exciter == ExciterStrike || exciter == ExciterPluck) && (place.phrase == nullptr || !place.phrase->together()))
				rhythm.melody(written, MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), part.plan);
		}
		else if (isImpulsive(engine.body(leader).exciter))
		{
			Spots spots;
			const int count = spotsOf(engine, leader, modules, spots);
			if (count > 0)
				rhythm.drums(written, spots.data(), count, part.plan);
		}
		besides(part, engine, place, ppq);
	}

	double LiveStrokes::follow(int leader, unsigned modules, const Place &place, Engine &engine, double ppq, double secondsPerQuarter, bool landed)
	{
		auto &part = parts[static_cast<std::size_t>(leader)];
		std::array<double, NUM_MODULES> fullness{};
		double most = 0.0;
		for (int m = leader; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0)
				most = std::max(most, fullness[static_cast<std::size_t>(m)] = engine.fullness(m));
		if (most > live::RISEN)
			part.risen = true;
		else if (most < live::RESTED && std::exchange(part.risen, false))
			++part.idea; // heard from the next bar on
		prepare(part, engine, leader, modules, place, ppq, secondsPerQuarter);

		const double step = place.step();
		if (landed) // his entry has just struck this beat
			part.last = step;
		if (step < part.last - live::LEAST) // the loop came round, or the song moved back
		{
			part.last = place.start > 0.0 || step > 1.0 ? step - 1.0e-3 : NOTHING;
			part.next = 0;
		}
		auto &plan = part.plan;
		while (part.next < plan.count && plan[part.next].at <= part.last)
			++part.next;
		const auto turn = static_cast<long long>(std::floor(ppq / place.loop));
		const bool varied = turn % live::VARY_EVERY == live::VARY_EVERY - 1;
		const SeededChance chance{part.score};
		bool changed = false;
		for (; part.next < plan.count && plan[part.next].at <= step; ++part.next)
		{
			auto &one = plan[part.next];
			const double full = fullness[static_cast<std::size_t>(one.module)];
			const double moved = varied ? live::VARY * (chance(static_cast<int>(turn % 4096) * SEQ_CAPACITY + static_cast<int>(one.at), VARY_QUESTION) - 0.5) : 0.0;
			const bool plays = full > live::STILL && !isWritten(one, part) && one.rank + moved <= live::REACH_FROM + live::REACH_SPAN * std::pow(full, live::EARLY);
			changed |= plays || one.heard;
			one.heard = plays;
			if (!plays)
				continue;
			engine.addStroke(one.module, one.key, one.velocity);
			lifts[static_cast<std::size_t>(one.module)] = ppq + (one.until - step) * place.grid.quarters();
		}
		part.last = step;
		if (changed)
			publish(part);
		// The next bar and the end of the loop are places too: what falls on them is on time, whatever the size of the blocks.
		const double bar = place.grid.barQuarters(), turned = std::min((part.bar + 1) * bar, place.loop) - place.position;
		return std::min(turned, part.next < plan.count ? (plan[part.next].at - step) * place.grid.quarters() : FAR);
	}

	bool LiveStrokes::isWritten(const LiveStroke &one, const Part &part) const
	{
		const auto pattern = cue.pattern(one.module);
		if (data.phrases.enabled(pattern)) // another phrase is planned again at once
			return false;
		const auto step = static_cast<std::size_t>(one.at);
		return one.at == std::floor(one.at) && part.grid == data.trackGrid(pattern) && step < SEQ_CAPACITY && data.steps(pattern)[step].gate.load();
	}

	void LiveStrokes::publish(const Part &part)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if ((part.modules >> m & 1u) == 0)
				continue;
			auto &buffer = turns[static_cast<std::size_t>(m)];
			auto &turn = buffer.writeSlot();
			turn.pattern = cue.pattern(m);
			turn.count = 0;
			turn.loop = part.loop;
			turn.stamp = ++stamp;
			for (const auto &one : part.plan)
				if (one.heard && one.module == m)
					turn.add({part.start + one.at * part.grid.quarters(), (one.until - one.at) * part.grid.quarters(), one.key, one.velocity});
			buffer.publish();
		}
	}

	void LiveStrokes::forget(Part &part)
	{
		if (part.modules == 0)
			return;
		part.plan.count = 0;
		publish(part); // nothing is added any more, nothing is shown
		part.modules = 0;
		part.pattern = {};
		part.bar = -1;
		part.risen = false;
	}

	void LiveStrokes::render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count)
	{
		if (!transport.playing || cue.scene() < 0 || transport.bpm <= 0.0 || !engine.follows())
		{
			if (transport.playing) // nobody follows any more: the score alone is heard, and shown
				for (auto &part : parts)
					forget(part);
			stop(engine);
			phrases.render(engine, buses, transport, sampleRate, start, count);
			return;
		}
		const double perSample = transport.bpm / (SECONDS_PER_MINUTE * sampleRate), secondsPerQuarter = SECONDS_PER_MINUTE / transport.bpm;
		const int end = start + count;
		while (start < end)
		{
			const double now = transport.ppq + (start + 0.5) * perSample; // half a sample ahead, as the phrases
			int until = end;
			const auto within = [&](double quarters)
			{
				if (quarters < (end - start) * perSample)
					until = std::min(until, start + std::max(1, static_cast<int>(std::ceil(quarters / perSample))));
			};
			unsigned played = 0;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				if ((played >> m & 1u) != 0) // with another one
				{
					parts[static_cast<std::size_t>(m)].modules = 0;
					continue;
				}
				if (enters(engine, m))
				{
					const unsigned together = entering(engine, m);
					played |= together;
					forget(parts[static_cast<std::size_t>(m)]);
					within(enter(m, together, engine, transport, now, secondsPerQuarter));
					continue;
				}
				const bool landed = land(m, engine, now, transport.grid.quarters());
				Place place;
				if (!engine.addsStrokes(m) || !locate(m, now, place))
				{
					forget(parts[static_cast<std::size_t>(m)]);
					continue;
				}
				const unsigned together = hands(engine, m, place, now);
				played |= together;
				within(follow(m, together, place, engine, now, secondsPerQuarter, landed));
			}
			for (int m = 0; m < NUM_MODULES; ++m)
				if (auto &lift = lifts[static_cast<std::size_t>(m)]; lift != NOTHING)
				{
					if (lift <= now || lift > now + 1.0 + SEQ_CAPACITY) // the time has come, or the song moved back
					{
						engine.releaseSequencerModule(m);
						lift = NOTHING;
					}
					else
						within(lift - now);
				}
			phrases.render(engine, buses, transport, sampleRate, start, until - start);
			start = until;
		}
	}

	void LiveStrokes::stop(Engine &engine)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if (std::exchange(lifts[static_cast<std::size_t>(m)], NOTHING) != NOTHING)
				engine.releaseSequencerModule(m);
			auto &part = parts[static_cast<std::size_t>(m)]; // what was heard last stays in sight, to be kept
			part.modules = 0;
			part.bar = -1;
			part.risen = false;
			part.idea = 0;
		}
		for (auto &entrance : entrances)
			entrance.modules = 0;
		standing = {};
	}
}
