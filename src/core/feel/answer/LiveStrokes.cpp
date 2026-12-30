// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/LiveStrokes.h"
#include "core/engine/Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include "core/feel/AttackField.h"
#include "core/drums/Drums.h"
#include "core/feel/FigureEar.h"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "core/feel/answer/Groove.h"
#include "core/drums/HeadSpots.h"
#include "core/feel/answer/LiveConstants.hpp"
#include "core/feel/answer/LiveEntry.h"
#include "core/feel/answer/LiveRhythm.h"
#include "core/feel/answer/LiveSolo.h"
#include "core/tuning/MusicalScales.h"
#include "models/bodies/ExciterType.hpp"

namespace instrument
{
	namespace
	{
		constexpr double FAR = std::numeric_limits<double>::infinity();
		constexpr int DEFAULT_KEY = 60; // of a body that has one sound and a pattern that has not come yet
		constexpr double LATE = 0.005; // quarters: of a stroke, for a song that does not move in even blocks
		constexpr int VARY_QUESTION = 40; // asked of chance

		constexpr std::uint64_t NOTHING_YET = 0xCBF29CE484222325ull; // where a mix starts: from a small number, one like it would give 0
		std::uint64_t mix(std::uint64_t sum, std::uint64_t value) { return (sum ^ value) * 0x100000001B3ull; } // FNV-1a

		// Written on the grid, and not where a hand once played it.
		bool isRound(double quarters)
		{
			return std::abs(8.0 * quarters - std::round(8.0 * quarters)) < 1.0e-4 || std::abs(12.0 * quarters - std::round(12.0 * quarters)) < 1.0e-4;
		}

		double landingOf(const StrokeSpot *spots, int count, int module, int key)
		{
			const auto *found = std::find_if(spots, spots + count, [=](const StrokeSpot &spot) { return spot.key == LiveRhythm::spotKey(module, key); });
			return found != spots + count ? found->landing : 0.0;
		}

		// Where the hand that goes into this roll comes out of it: one stroke after the last.
		double rollEnd(const LivePlan &plan, const LiveStroke &one)
		{
			double last = one.at, before = one.at;
			for (const auto &other : plan)
				if (other.roll == one.roll && other.at > last)
				{
					before = last;
					last = other.at;
				}
			return 2.0 * last - before;
		}

		bool sameBars(const SequencerGrid &a, const SequencerGrid &b) { return a == b; }
	}

	bool LiveStrokes::drums(const Engine &engine, int module) { return Drums::playsStrokes(engine.parts().body(module)); }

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
		const unsigned musician = engine.parts().handsOf(module);
		Place other;
		for (int m = module + 1; m < NUM_MODULES; ++m)
			if ((musician >> m & 1u) != 0 && drums(engine, m) && engine.parts().addsStrokes(m) && locate(m, ppq, other) && sameBars(other.grid, place.grid) &&
				std::abs(other.position - place.position) < live::LEAST * place.grid.quarters())
				all |= 1u << m;
		return all;
	}

	void LiveStrokes::gather(const Engine &engine, int t, const Place &place, WrittenSheet &sheet) const
	{
		const bool struck = place::isModule(t) && drums(engine, t), hit = place::isModule(t) && isImpulsive(engine.parts().body(t).exciter);
		const auto add = [&](double at, double end, int key, float velocity, bool placed, bool chord, float contact)
		{
			// Neither the open strings beside a melody nor a pad without a stroke are its line.
			if (!engine.parts().strikes(t, key) && (!struck || Drums::answers(engine.parts().body(t), key)))
				sheet.add({at, end, t, struck ? FIRST_PAD_KEY + Drums::padOf(key) : key, velocity, placed && hit, chord, key, contact});
		};
		if (place.phrase != nullptr)
		{
			const double step = place.grid.quarters(), limit = std::min<double>(place.grid.count(), place.limit());
			const auto &notes = place.phrase->notes;
			const bool chord = place.phrase->together(), loose = !place.phrase->locked[NOTE_LANE] && !place.phrase->drone && !place.phrase->ensemble;
			// On one line, a note that starts inside another one slides from it, or is not heard.
			const auto alone = [&](const PhraseNote &note)
			{
				return std::none_of(notes.begin(), notes.end(), [&](const PhraseNote &other) { return &other != &note && other.start <= note.start && other.end() > note.start + 1.0e-6; });
			};
			for (const auto &note : notes)
				if (const double at = (note.start - place.start) / step; at < limit && at + note.length / step > 0.0)
					add(at, at + note.length / step, note.note, note.velocity, loose && isRound(note.start) && (chord || alone(note)), chord, note.contact);
			return;
		}
		const auto &steps = data.steps(place.pattern);
		const int count = place.grid.count();
		int gates = 0, ending = -1;
		for (int i = 0; i < count; ++i)
			if (steps[static_cast<std::size_t>(i)].gate.load())
			{
				++gates;
				ending = i;
			}
		// Whether the one before slides into what comes next: right after it, or as long as it holds.
		const auto slides = [&](int from, int to) { return from >= 0 && steps[static_cast<std::size_t>(from)].slide.load() && (to == from + 1 || steps[static_cast<std::size_t>(from)].hold.load()); };
		int before = -1;
		for (int i = 0; i < count; ++i)
			if (const auto &step = steps[static_cast<std::size_t>(i)]; step.gate.load())
			{
				int end = i + 1;
				while (step.hold.load() && end < count && !steps[static_cast<std::size_t>(end)].gate.load())
					++end;
				// One that slides from the last is no attack, one that holds the whole loop has only one.
				add(i, end, step.note.load(), step.velocity.load(), !(before >= 0 ? slides(before, i) : slides(ending, i + count)) && !(gates == 1 && step.hold.load()), false, static_cast<float>(SEQ_ARTICULATION_INHERIT));
				before = i;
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
				count += HeadSpots::of(engine.parts().body(m), spots.data() + first);
			else // it has one sound, wherever it is struck
				spots[static_cast<std::size_t>(count++)] = {keyOf(m), 0.0, HeadSpots::ring(engine.parts().body(m))};
			// From the deepest to the lightest, the wide heads come before the narrow ones (PlayerHands).
			int wider = 0;
			for (int other = leader; other < NUM_MODULES; ++other)
				if ((modules >> other & 1u) != 0 && other != m)
					wider += engine.parts().body(other).size > engine.parts().body(m).size || (engine.parts().body(other).size == engine.parts().body(m).size && other < m) ? 1 : 0;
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
		return engine.parts().entersNext(module) && id.valid() && !engine.parts().isBlank(id) && !data.phrases.notesLocked(id);
	}

	unsigned LiveStrokes::entering(const Engine &engine, int module) const
	{
		unsigned all = 1u << module;
		for (int m = module + 1; drums(engine, module) && m < NUM_MODULES; ++m)
			if ((engine.parts().handsOf(module) >> m & 1u) != 0 && drums(engine, m) && enters(engine, m))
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
			const SeededChance chance{mix(mix(NOTHING_YET, static_cast<std::uint64_t>(std::llround(start * 960.0))), modules)};
			LiveEntry(grid, secondsPerQuarter * grid.quarters(), chance).plan(engine.heardBy(leader), start, ppq, most, spots.data(), count, entrance.plan);
			// His hands are there already: the way they will play the bar that comes.
			StrokeTiming timing;
			const auto pocket = engine.pocket(leader, grid, transport.barOrigin);
			double before = step;
			for (int i = 0; i + 1 < entrance.plan.count; ++i)
			{
				auto &one = entrance.plan[i];
				const StrokeMoment moment{start + one.at * grid.quarters(), one.at * grid.quarters(), one.velocity, one.module, landingOf(spots.data(), count, one.module, one.key)};
				one.at = std::max(before, one.at + timing.place(moment, grid, pocket, engine.parts().loose(one.module), engine.rising(leader), secondsPerQuarter) / grid.quarters());
				before = one.at;
			}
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

	void LiveStrokes::begin(const Exchange &asked, Engine &engine, double secondsPerQuarter)
	{
		leaveFloor();
		solo.stamp = asked.stamp;
		solo.next = solo.plan.count = 0;
		solo.timing.rest();
		int first = NUM_MODULES;
		for (int m = NUM_MODULES - 1; m >= 0; --m)
			if ((engine.parts().handsOf(asked.track) >> m & 1u) != 0 && engine.ears().willing(m))
			{
				solo.modules |= 1u << m;
				first = m;
			}
		if (solo.modules == 0)
			return;
		Spots spots;
		const int count = spotsOf(engine, first, solo.modules, spots);
		// The same question, asked again there, has the same answer.
		const SeededChance chance{mix(mix(NOTHING_YET, static_cast<std::uint64_t>(std::llround(asked.first().quarter * 960.0))), solo.modules)};
		LiveSolo::plan(asked, StrokeParts(spots.data(), count, chance), secondsPerQuarter, solo.plan);
		for (auto &one : solo.plan)
			one.landing = landingOf(spots.data(), count, one.module, one.key);
	}

	double LiveStrokes::answer(Engine &engine, const TransportState &transport, double now, double ahead, double secondsPerQuarter)
	{
		const auto &ears = engine.ears();
		const auto *asked = ears.answer(now);
		if (asked == nullptr)
		{
			leaveFloor(); // he is back, or it is over: the hand gives the stroke that it has begun, no other
			return FAR;
		}
		if (asked->stamp != solo.stamp)
			begin(*asked, engine, secondsPerQuarter);
		const double moved = ears.steady(0.0);
		auto grid = transport.grid;
		grid.bars = 1;
		unsigned added = 0;
		for (; solo.next < solo.plan.count && solo.plan[solo.next].at - moved <= ahead; ++solo.next)
		{
			const auto &one = solo.plan[solo.next];
			const double quarter = one.at - moved;
			if (quarter < now - LATE)
				continue;
			const StrokeMoment moment{quarter, quarter - transport.barOrigin, one.velocity, one.module, one.landing};
			ComingStroke stroke;
			stroke.due = std::max(now, quarter + solo.timing.place(moment, grid, engine.pocket(asked->track, grid, transport.barOrigin), engine.parts().loose(one.module), 0.0, secondsPerQuarter));
			stroke.module = one.module;
			stroke.pattern = cue.pattern(one.module);
			stroke.stroke.key = one.key;
			stroke.stroke.velocity = one.velocity;
			stroke.until = one.until - moved;
			await(stroke);
			const auto m = static_cast<std::size_t>(one.module);
			if (Place place; locate(one.module, ahead, place) && solo.shown[m] < Exchange::MOST)
			{
				const double at = place.position + quarter - ahead;
				solo.seen[m][static_cast<std::size_t>(solo.shown[m]++)] = {at - std::floor(at / place.loop) * place.loop, one.until - one.at, one.key, one.velocity};
				added |= 1u << one.module;
			}
		}
		show(added);
		return solo.next < solo.plan.count ? solo.plan[solo.next].at - moved - ahead : FAR;
	}

	void LiveStrokes::leaveFloor()
	{
		const unsigned modules = std::exchange(solo.modules, 0u);
		if (modules == 0)
			return;
		solo.shown.fill(0);
		show(modules);
	}

	void LiveStrokes::show(unsigned modules)
	{
		for (const auto &part : parts)
			if ((part.modules & modules) != 0)
				publish(part);
	}

	bool LiveStrokes::settle(Part &part, Engine &engine, std::uint64_t nuance)
	{
		if (std::exchange(part.settling, false))
		{
			part.settled = part.figure;
			part.settledGait = part.gait;
			part.settledScore = nuance;
		}
		// One undo, or another figure, and it leans on the score again.
		const bool written = part.settledScore == nuance && part.settledGait == part.gait &&
							 ((part.settled.cells == 0 && part.figure.cells == 0) || FigureEar::alike(part.settled, part.figure) >= mirror::SETTLED);
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((part.modules >> m & 1u) != 0)
				engine.ears().settleFigure(m, written);
		return written;
	}

	void LiveStrokes::remember(const Part &part)
	{
		lastPlan = part.plan;
		lastWritten = part.written;
	}

	// The strokes that both plans have were heard already: nothing goes out and comes back on the screen.
	void LiveStrokes::recall(Part &part, bool samePlan) const
	{
		const auto same = [](const auto &a, const auto &b) { return a.at == b.at && a.module == b.module && a.key == b.key; };
		const auto each = [&same](auto &now, const auto &before, const auto &take)
		{
			auto from = before.begin();
			for (auto &one : now)
			{
				while (from != before.end() && from->at < one.at)
					++from;
				for (auto other = from; other != before.end() && other->at == one.at; ++other)
					if (same(one, *other))
						take(one, *other);
			}
		};
		each(part.written, lastWritten, [](WrittenStroke &one, const WrittenStroke &before) { one.leaned = before.leaned; });
		if (!samePlan)
			each(part.plan, lastPlan, [](LiveStroke &one, const LiveStroke &before) { one.heard = before.heard; });
	}

	void LiveStrokes::prepare(Part &part, Engine &engine, int leader, unsigned modules, const Place &place, double ppq, double behind, double secondsPerQuarter)
	{
		const int bar = static_cast<int>(place.position / place.grid.barQuarters());
		const bool same = part.modules == modules && part.pattern == place.pattern && part.grid == place.grid && part.start == place.start;
		const auto figure = engine.ears().figure(leader, ppq - place.position + place.start, place.grid.quarters());
		const unsigned identity = engine.ears().figureIdentity(leader);
		const int gait = drums(engine, leader) || !engine.parts().pitched(leader, keyOf(leader)) ? engine.ears().gait(leader) : 0;
		const std::uint64_t followed = figure.any() ? mix(mix(mix(NOTHING_YET, identity), static_cast<std::uint64_t>(figure.first)), static_cast<std::uint64_t>(std::llround(64.0 * figure.weight))) : 0;
		const std::uint64_t lean = gait != 0 ? mix(mix(NOTHING_YET, followed), static_cast<std::uint64_t>(gait + 2)) : followed;
		const double begins = ppq - place.position + place.start; // it comes again at each turn of the loop, and moves with a jump of the song
		if (gait < 0)
			for (int m = leader; m < NUM_MODULES; ++m)
				if ((modules >> m & 1u) != 0)
					engine.ears().recedeFrom(m, begins);
		if (same && part.bar == bar && part.phrase == place.phrase && part.lean == lean && !part.settling)
			return;
		remember(part);
		part.lean = lean;
		part.gait = gait;
		if (!same)
		{
			// Going on from one stretch of a long roll to the next, its first beat is to be played; anywhere else, only what comes.
			const bool goesOn = part.modules == modules && part.pattern == place.pattern && place.start == part.start + part.grid.sceneQuarters();
			part.last = goesOn ? NOTHING : place.step() - behind - 1.0e-3; // `behind`: from what is heard now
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
		auto &written = part.written;
		written.count = 0;
		Place there;
		for (int m = leader; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0 && (m == leader || locate(m, ppq, there)))
				gather(engine, m, m == leader ? place : there, written);
		std::sort(written.begin(), written.end(), [](const WrittenStroke &a, const WrittenStroke &b) { return a.at != b.at ? a.at < b.at : a.module != b.module ? a.module < b.module : a.key < b.key; });
		part.coming = 0;
		while (part.coming < written.count && written.strokes[static_cast<std::size_t>(part.coming)].at <= part.last)
			++part.coming;
		std::uint64_t score = NOTHING_YET;
		std::uint64_t nuance = score;
		for (const auto &one : written)
		{
			score = mix(mix(score, static_cast<std::uint64_t>(std::llround(one.at * 960.0))), static_cast<std::uint64_t>(LiveRhythm::spotKey(one.module, one.key)));
			nuance = mix(mix(nuance, score), static_cast<std::uint64_t>(std::llround(1.0e5 * one.velocity)));
		}
		if (figure.any())
			part.figure = figure.figure;
		const bool alreadyWritten = settle(part, engine, nuance);
		if (gait < 0)
			for (int m = leader; m < NUM_MODULES; ++m)
				if ((modules >> m & 1u) != 0)
				{
					auto half = LiveRhythm::half(written, place.grid, m);
					half.start = begins;
					half.loop = place.loop <= place.grid.sceneQuarters() ? place.loop : 0.0;
					engine.ears().recede(m, half);
				}
		score = mix(score, static_cast<std::uint64_t>(part.idea));
		Spots spots;
		const int count = drums(engine, leader) || !engine.parts().pitched(leader, written.count > 0 ? written.strokes[0].key : DEFAULT_KEY) ? spotsOf(engine, leader, modules, spots) : 0;
		for (auto &one : written)
			one.landing = landingOf(spots.data(), count, one.module, one.key);
		std::uint64_t leaned = lean;
		for (const double share : figure.shares)
			leaned = lean != 0 ? mix(leaned, static_cast<std::uint64_t>(std::llround(256.0 * share))) : 0;
		if (same && score == part.score && leaned == part.leaned)
			return recall(part, true);
		const bool goesOnSame = same && score == part.score;
		part.score = score;
		part.leaned = leaned;
		part.plan.count = 0;
		part.next = 0;
		if (written.count == 0)
			return;
		const LiveRhythm rhythm(place.grid, place.limit(), secondsPerQuarter * place.grid.quarters(), SeededChance{score}, &figure);
		if (!drums(engine, leader) && engine.parts().pitched(leader, written.strokes[0].key))
		{
			const int exciter = engine.parts().body(leader).exciter;
			if ((exciter == ExciterStrike || exciter == ExciterPluck) && (place.phrase == nullptr || !place.phrase->together()))
				rhythm.melody(written, MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), part.plan);
		}
		else if (isImpulsive(engine.parts().body(leader).exciter))
		{
			if (count > 0)
				rhythm.drums(written, spots.data(), count, drums(engine, leader), part.plan);
			if (gait > 0 && !alreadyWritten)
				rhythm.twice(written, part.plan);
			for (auto &one : part.plan)
				one.landing = landingOf(spots.data(), count, one.module, one.key);
		}
		besides(part, engine, place, ppq);
		if (goesOnSame) // only the figure is another one
			recall(part, false);
	}

	bool LiveStrokes::isPlayed(const LiveStroke &one, Part &part, const Engine &engine, double fullness, double crowd, double moved, bool rolls, double quarter, double ofAStep)
	{
		if (one.doubles)
			return !part.rolls.busy(quarter) && !isWritten(one, part) && engine.parts().addsStrokes(one.module);
		const double reach = live::REACH_FROM + live::REACH_SPAN * std::pow(fullness, live::EARLY), rank = one.rank + moved;
		if (one.roll != 0) // what has begun goes to its end
			return (part.rolls.busy(quarter) || (rolls && fullness > live::STILL && !isWritten(one, part))) && part.rolls.plays(one.roll, one.start, rank, reach, crowd, quarter, quarter + (rollEnd(part.plan, one) - one.at) * ofAStep);
		return fullness > live::STILL && !part.rolls.busy(quarter) && !isWritten(one, part) && rank <= reach && engine.parts().addsStrokes(one.module);
	}

	bool LiveStrokes::isHeard(const Engine &engine, int module) const
	{
		return data.tracks[static_cast<std::size_t>(module)].running.load() && data.isAudible(module) && engine.parts().acceptsStep(module);
	}

	void LiveStrokes::hand(const WrittenStroke &one, Part &part, Engine &engine, double place, double due, double now, double perSample)
	{
		const double asked = place - now, away = due - place;
		if (!one.placed || asked < perSample || std::abs(away) < perSample || !isHeard(engine, one.module))
			return; // its track plays it, on the grid
		HandedStroke stroke{one.asked, one.velocity, {}, false, one.chord};
		stroke.touch.hardness = one.contact;
		if (const auto pattern = cue.pattern(one.module); !data.phrases.enabled(pattern))
		{
			const auto step = static_cast<std::size_t>(std::lround(one.at));
			if (step >= SEQ_CAPACITY || !data.steps(pattern)[step].gate.load())
				return; // erased since
			stroke.key = data.steps(pattern)[step].note.load();
			stroke.velocity = data.steps(pattern)[step].velocity.load();
			stroke.touch = data.touch(pattern, static_cast<int>(step));
		}
		if (away > 0.0)
			return engine.delayStroke(one.module, stroke.key, one.chord, static_cast<int>(std::lround(away / perSample)), static_cast<int>(std::ceil(asked / perSample)));
		// Before its place: not while a recording may erase it, nor in a chord that takes its keys from what is heard at that moment.
		if (phrases.records() || (one.chord && engine.parts().pitched(one.module, stroke.key)))
			return;
		ComingStroke early;
		early.due = std::max(now, due);
		early.module = one.module;
		early.pattern = cue.pattern(one.module);
		early.stroke = stroke;
		early.stroke.lean = engine.ears().lean(one.module, place);
		early.written = true;
		early.ahead = place - early.due;
		await(early);
	}

	void LiveStrokes::await(const ComingStroke &one)
	{
		if (waits < static_cast<int>(waiting.size()))
			waiting[static_cast<std::size_t>(waits++)] = one;
	}

	void LiveStrokes::dropComing(unsigned modules)
	{
		waits = static_cast<int>(std::remove_if(waiting.begin(), waiting.begin() + waits, [modules](const ComingStroke &one) { return (modules >> one.module & 1u) != 0; }) - waiting.begin());
	}

	double LiveStrokes::strikeComing(Engine &engine, double now, double perSample)
	{
		double next = FAR;
		int kept = 0;
		for (int i = 0; i < waits; ++i)
		{
			const auto one = waiting[static_cast<std::size_t>(i)];
			if (one.due > now + 1.0 || one.due < now - LATE || one.pattern != cue.pattern(one.module) || !isHeard(engine, one.module))
				continue; // the song has jumped, or plays something else
			if (one.due > now)
			{
				next = std::min(next, one.due - now);
				waiting[static_cast<std::size_t>(kept++)] = one;
				continue;
			}
			auto &lift = lifts[static_cast<std::size_t>(one.module)];
			if (one.written)
			{
				engine.strikeAhead(one.module, one.stroke, static_cast<int>(std::ceil(one.ahead / perSample)));
				lift = NOTHING; // the hand has left what it added
				continue;
			}
			engine.addStroke(one.module, one.stroke.key, one.stroke.velocity, one.share);
			lift = std::max(one.until, now + LATE);
		}
		waits = kept;
		return next;
	}

	double LiveStrokes::follow(int leader, unsigned modules, const Place &place, Engine &engine, double now, double ahead, double secondsPerQuarter, double perSample, bool landed)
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
		const double ofAStep = place.grid.quarters(), behind = (ahead - now) / ofAStep;
		if ((kept.load(std::memory_order_relaxed) & modules) != 0)
		{
			kept.fetch_and(~modules);
			part.settling = true;
		}
		prepare(part, engine, leader, modules, place, ahead, behind, secondsPerQuarter);

		const double step = place.step();
		auto &plan = part.plan;
		auto &written = part.written;
		if (landed) // his entry has just struck this beat
			part.last = step - behind;
		if (step < part.last - live::LEAST) // the loop came round, or the song moved back
		{
			part.last = place.start > 0.0 || step > 1.0 + behind ? step - 1.0e-3 : NOTHING;
			part.next = part.coming = 0;
		}
		while (part.next < plan.count && plan[part.next].at <= part.last)
			++part.next;
		while (part.coming < written.count && written.strokes[static_cast<std::size_t>(part.coming)].at <= part.last)
			++part.coming;
		const auto turn = static_cast<long long>(std::floor(ahead / place.loop));
		const bool varied = turn % live::VARY_EVERY == live::VARY_EVERY - 1;
		const SeededChance chance{part.score};
		bool changed = false;
		const auto nextAt = [&]
		{
			return std::min(part.next < plan.count ? plan[part.next].at : FAR, part.coming < written.count ? written.strokes[static_cast<std::size_t>(part.coming)].at : FAR);
		};
		if (nextAt() <= step)
		{
			const auto pocket = engine.pocket(leader, place.grid, ahead - place.position);
			const double crowd = engine.crowd(leader);
			const auto &ears = engine.ears();
			const auto pulse = ears.pulse(leader, ahead);
			// All his strokes go through his hands, in their order.
			const auto due = [&](const StrokeMoment &moment)
			{
				return moment.quarter + part.timing.place(moment, part.grid, pocket, engine.parts().loose(moment.head), engine.rising(moment.head), secondsPerQuarter);
			};
			for (double at = nextAt(); at <= step; at = nextAt())
			{
				const double quarter = ahead - (step - at) * ofAStep, fromStart = place.start + at * ofAStep;
				if (part.coming < written.count && written.strokes[static_cast<std::size_t>(part.coming)].at <= at) // the score first
				{
					auto &one = written.strokes[static_cast<std::size_t>(part.coming++)];
					if (at < 0.0) // what rings from the bars before was struck there
						continue;
					const double leaning = ears.figureLean(one.module, quarter);
					const float leaned = leaning == 0.0 ? 0.0f : static_cast<float>(FeelRange::effort(FeelRange::odds(one.velocity) + leaning));
					changed |= std::exchange(one.leaned, leaned) != leaned;
					hand(one, part, engine, quarter, due({quarter, fromStart, one.velocity, one.module, one.landing}), now, perSample);
					continue;
				}
				auto &one = plan[part.next++];
				const double moved = varied ? live::VARY * (chance(static_cast<int>(turn % 4096) * SEQ_CAPACITY + static_cast<int>(one.at), VARY_QUESTION) - 0.5) : 0.0;
				const double held = one.heard && ears.figureLean(one.module, quarter) > 0.0 ? mirror::HOLDS : 0.0;
				const bool plays = !ears.quiet(one.module, quarter) &&
								   isPlayed(one, part, engine, fullness[static_cast<std::size_t>(one.module)], crowd, moved + ears.later(one.module, pulse) - held, part.gait <= 0 && ears.letsRoll(one.module, pulse), quarter, ofAStep);
				changed |= plays || one.heard;
				one.heard = plays;
				if (!plays)
					continue;
				ComingStroke added;
				added.due = std::max(now, due({quarter, fromStart, one.force(), one.module, one.landing}));
				added.module = one.module;
				added.pattern = cue.pattern(one.module);
				added.stroke.key = one.key;
				added.stroke.velocity = one.velocity;
				added.share = one.share;
				added.until = quarter + (one.until - one.at) * ofAStep;
				await(added);
			}
		}
		part.last = step;
		if (changed)
			publish(part);
		// The next bar and the end of the loop are places too: what falls on them is on time, whatever the size of the blocks.
		const double bar = place.grid.barQuarters(), turned = std::min((part.bar + 1) * bar, place.loop) - place.position;
		return std::min(turned, (nextAt() - step) * ofAStep);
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
			turn.count = turn.accented = turn.answered = 0;
			for (int i = 0; i < solo.shown[static_cast<std::size_t>(m)]; ++i)
				turn.answer(solo.seen[static_cast<std::size_t>(m)][static_cast<std::size_t>(i)]);
			turn.loop = part.loop;
			turn.stamp = ++stamp;
			for (const auto &one : part.plan)
				if (one.heard && one.module == m)
					turn.add({part.start + one.at * part.grid.quarters(), (one.until - one.at) * part.grid.quarters(), one.key, one.force()});
			for (const auto &one : part.written)
				if (one.module == m && one.leaned > 0.0f && std::abs(one.leaned - one.velocity) >= mirror::SHOWN)
					turn.accent({part.start + one.at * part.grid.quarters(), (one.end - one.at) * part.grid.quarters(), one.asked, one.leaned});
			buffer.publish();
		}
	}

	void LiveStrokes::forget(Part &part)
	{
		if (part.modules == 0)
			return;
		part.plan.count = part.written.count = 0;
		publish(part); // nothing is added any more, nothing is shown
		dropComing(part.modules);
		part.timing.rest();
		part.rolls.rest();
		part.modules = 0;
		part.pattern = {};
		part.bar = -1;
		part.risen = false;
	}

	void LiveStrokes::render(Engine &engine, const OutputBuses &buses, const TransportState &transport, double sampleRate, int start, int count)
	{
		if (!transport.playing || cue.scene() < 0 || transport.bpm <= 0.0 || !engine.parts().follows())
		{
			if (transport.playing) // nobody follows any more: the score alone is heard, and shown
				for (auto &part : parts)
					forget(part);
			stop(engine);
			phrases.render(engine, buses, transport, sampleRate, start, count);
			return;
		}
		const double perSample = transport.bpm / (SECONDS_PER_MINUTE * sampleRate), secondsPerQuarter = SECONDS_PER_MINUTE / transport.bpm, lead = timing::LEAD / secondsPerQuarter;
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
			engine.ears().turnBar(now + lead); // a figure is taken up on a first beat, before anybody plays it
			within(engine.ears().untilBar(now + lead));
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
				if (!engine.parts().addsStrokes(m) || !locate(m, now + lead, place))
				{
					forget(parts[static_cast<std::size_t>(m)]);
					continue;
				}
				const unsigned together = hands(engine, m, place, now + lead);
				played |= together;
				within(follow(m, together, place, engine, now, now + lead, secondsPerQuarter, perSample, landed));
			}
			within(answer(engine, transport, now, now + lead, secondsPerQuarter));
			within(strikeComing(engine, now, perSample));
			for (int m = 0; m < NUM_MODULES; ++m)
				if (auto &lift = lifts[static_cast<std::size_t>(m)]; lift != NOTHING)
				{
					if (lift <= now || lift > now + 1.0 + SEQ_CAPACITY) // the time has come, or the song moved back
					{
						engine.restLine(m);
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
		leaveFloor();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if (std::exchange(lifts[static_cast<std::size_t>(m)], NOTHING) != NOTHING)
				engine.restLine(m);
			auto &part = parts[static_cast<std::size_t>(m)]; // what was heard last stays in sight, to be kept
			part.modules = 0;
			part.bar = -1;
			part.risen = false;
			part.idea = 0;
			part.timing.rest();
			part.rolls.rest();
		}
		for (auto &entrance : entrances)
			entrance.modules = 0;
		waits = 0;
		standing = {};
	}
}
