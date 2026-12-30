// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/rolls/RollsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/CoreConstants.hpp"
#include "core/gestures/GestureTargets.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseEvents.h"
#include "core/rolls/PhraseLine.h"
#include "core/tuning/MusicalScales.h"
#include "core/rolls/RollSwitch.h"
#include "core/strings/StringSetConstants.hpp"
#include "models/sequencer/SequencerData.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		double pitchAt(const Phrase &phrase, double time, double knob = 0.0)
		{
			const auto *note = phrase.noteAt(time);
			return note != nullptr ? PhraseLine::pitchAt(phrase, *note, time, knob) : -1.0;
		}

		bool near(double a, double b, double by = 0.06) { return std::abs(a - b) < by; }

		bool lines()
		{
			Phrase p;
			p.length = 8.0;
			PhraseLine::hold(p, 38, 0.8f);
			PhraseLine::write(p, {{2.0, 38.0}, {3.0, 41.0}, {4.0, 40.5}}, 0.0);
			p.arrange();
			bool ok = check(p.notes.size() == 1 && near(pitchAt(p, 3.0), 41.0) && near(pitchAt(p, 2.5), 39.5) && near(pitchAt(p, 3.99), 40.5), "a drone follows the line that is drawn");
			ok &= check(near(pitchAt(p, 1.0), 38.0) && near(pitchAt(p, 6.0), 38.0), "and stays itself around it");
			PhraseLine::silence(p, 4.0, 5.0);
			ok &= check(p.noteAt(4.5) == nullptr && p.noteAt(3.9) != nullptr && p.noteAt(5.1) != nullptr, "a silence cuts it");
			PhraseLine::write(p, {{3.5, 40.0}, {5.5, 40.0}}, 0.0);
			ok &= check(p.notes.size() == 1 && near(pitchAt(p, 4.5), 40.0), "drawn over, the silence is closed and nothing begins again");

			// Over two notes the line goes through, whatever they are.
			Phrase two;
			two.length = 4.0;
			two.notes = {{0.0, 2.0, 40, 0.8f}, {2.0, 2.0, 45, 0.8f}};
			two.arrange();
			PhraseLine::write(two, {{1.0, 42.0}, {3.0, 44.0}}, 1.5);
			ok &= check(near(pitchAt(two, 1.99, 1.5), 43.0) && near(pitchAt(two, 2.01, 1.5), 43.0) && near(pitchAt(two, 0.5, 1.5), 40.0) && near(pitchAt(two, 3.5, 1.5), 45.0), "a line goes through two notes, wherever the knob stands");
			Phrase bare;
			bare.length = 4.0;
			PhraseLine::write(bare, {{1.0, 50.2}, {2.0, 52.0}}, 0.0);
			PhraseLine::write(bare, {{2.0, 52.0}, {2.0, 52.0}}, 0.0);
			PhraseLine::write(bare, {}, 0.0);
			return check(bare.notes.size() == 1 && bare.notes.front().start == 1.0 && near(bare.notes.front().length, 1.0) && near(pitchAt(bare, 1.0), 50.2), "over nothing, the line is a breath of its own") && ok;
		}

		bool events()
		{
			Phrase p;
			p.length = 8.0;
			PhraseEvents::write(p, LfoToot, 2.0, 0.0f);
			PhraseEvents::write(p, LfoCall, 5.0, 0.0f);
			p.arrange();
			auto all = PhraseEvents::of(p);
			bool ok = check(all.size() == 2 && all[0].target == LfoToot && near(all[0].from, 2.0) && near(all[0].to, 2.5) && all[1].target == LfoCall && all[1].from > 5.0 && all[1].to < 6.0, "a toot and a call are where they were put");
			auto moved = p;
			auto &call = moved.curve(LfoCall);
			for (auto &point : call)
				if (near(point.time, 5.2))
					point.bend = 0.35f;
			PhraseEvents::move(moved, PhraseEvents::extent(moved, all[1]), 1.0, 0.0f);
			const auto gestures = PhraseEvents::of(moved);
			ok &= check(gestures.size() == 2 && near(gestures[1].from, all[1].from - 4.0) && near(gestures[1].to, all[1].to - 4.0)
				&& std::any_of(call.begin(), call.end(), [](const auto &point) { return near(point.time, 1.2) && near(point.bend, 0.35); }), "a call takes its bends and both slopes along");
			PhraseEvents::write(moved, LfoToot, 4.0, 0.0f);
			PhraseEvents::move(moved, all[0], 6.0, 0.0f);
			const auto stopped = PhraseEvents::of(moved);
			ok &= check(stopped.size() == 3 && stopped[0].to < 4.0 && near(stopped[1].from, 4.0), "the next toot stops the first");
			auto edges = p;
			PhraseEvents::move(edges, all[0], -2.0, 0.0f);
			const auto first = PhraseEvents::of(edges);
			ok &= check(first.size() == 2 && near(first.front().from, 0.0) && near(first.front().to, 0.5), "the first beat keeps the whole toot");
			if (!first.empty())
				PhraseEvents::move(edges, first.front(), 10.0, 0.0f);
			const auto last = PhraseEvents::of(edges);
			ok &= check(last.size() == 2 && near(last.front().from, 7.5) && near(last.front().to, 8.0), "the last beat keeps the whole toot");
			moved.locked[LfoToot] = true;
			const auto kept = moved;
			PhraseEvents::move(moved, all[0], 0.0, 0.0f);
			ok &= check(moved == kept, "a locked toot stays put");
			PhraseEvents::remove(p, all[1], 0.0f);
			PhraseEvents::remove(p, all[0], 0.0f);
			p.arrange();
			const auto flat = [&](int target) { return std::all_of(p.curve(target).begin(), p.curve(target).end(), [](const auto &q) { return q.value == 0.0f; }); };
			return check(PhraseEvents::of(p).empty() && flat(LfoToot) && flat(LfoCall), "taken away, nothing is left of them") && ok;
		}

		bool switches()
		{
			auto data = std::make_unique<SequencerData>();
			auto &steps = data->steps({0, 1});
			const auto grid = data->trackGrid({0, 1});
			for (const int s : {0, 6, 8})
			{
				steps[static_cast<std::size_t>(s)].gate.store(true);
				steps[static_cast<std::size_t>(s)].note.store(50 + s);
			}
			const auto turn = [&](RollKind kind, const Phrase *from) { return RollSwitch::to(kind, from, steps, grid); };
			const auto says = [&] { return PhraseEdit::notesOf(steps, grid, grid.sceneQuarters()); };
			const auto first = says();
			auto drone = turn(RollKind::Drone, nullptr);
			bool ok = check(drone.enabled && drone.drone && drone.notes.size() == 1 && drone.notes.front().note == 50 && drone.notes.front().length == drone.length, "from the steps, a drone is one breath on their first note");
			PhraseLine::write(drone, {{1.0, 50.0}, {2.0, 53.0}}, 0.0);
			PhraseLine::silence(drone, 3.0, 3.5);
			drone.arrange();
			auto back = turn(RollKind::Steps, &drone);
			ok &= check(!back.enabled && says() == first && back.curve(LfoPitch).empty(), "back on the steps, they are as they were, and the line does not bend them");
			auto notes = turn(RollKind::Piano, &back);
			ok &= check(notes.enabled && !notes.drone && notes.notes == PhraseEdit::notesOf(steps, grid, notes.length), "as notes, they say what the steps say");
			notes.length = notes.loopEnd = 16.0;
			notes.notes.push_back({9.0, 2.0, 62, 0.5f});
			notes.arrange();
			auto again = turn(RollKind::Steps, &notes);

			// Through a session.
			data->phrases.set({0, 1}, again);
			const auto xml = data->toXml();
			auto read = std::make_unique<SequencerData>();
			read->fromXml(*xml);
			again = read->phrases.edit({0, 1});
			ok &= check(again.asides[0].notes.size() == notes.notes.size() && again.asides[1].notes.size() == 2 && !again.asides[1].pitch.empty(), "a session keeps what was put aside");
			ok &= check(turn(RollKind::Piano, &again).notes.size() == notes.notes.size(), "the notes beyond the steps are found again");
			const auto line = turn(RollKind::Drone, &again);
			ok &= check(line.notes.size() == 2 && near(pitchAt(line, 1.99), 53.0), "and so is the line");
			steps[2].gate.store(true);
			ok &= check(turn(RollKind::Piano, &again).notes == PhraseEdit::notesOf(steps, grid, 16.0), "steps that changed since are the ones that play");

			// Nothing written stays nothing, whatever plays it.
			auto &none = data->steps({0, 2});
			auto empty = RollSwitch::to(RollKind::Piano, nullptr, none, grid);
			bool blank = empty.enabled && empty.notes.empty() && empty.together();
			for (const auto kind : {RollKind::Drone, RollKind::Steps, RollKind::Piano, RollKind::Steps, RollKind::Drone})
			{
				empty = RollSwitch::to(kind, &empty, none, grid);
				blank &= empty.notes.empty();
			}
			return check(blank && PhraseEdit::notesOf(none, grid, 4.0).empty(), "a new roll is blank, and so are the steps it leaves") && ok;
		}

		bool brushes()
		{
			MusicalScale scale;
			scale.notes = (1u << 0) | (1u << 4) | (1u << 7);
			Phrase p;
			p.drone = p.enabled = true;
			PhraseLine::draw(p, {{0.0, 60.0}, {2.0, 72.0}}, 0.25, scale, 0);
			PhraseLine::draw(p, {{0.5, 68.0}, {2.5, 64.0}}, 0.25, scale, 0);
			p.arrange();
			bool ok = check(p.notes.size() == 2 && p.curve(LfoPitch).empty() && near(p.notes[0].offset(1.0), 6.0) &&
				near(p.notes[1].offset(1.0), -1.0), "independent strokes leave Tune alone");
			ok &= check(near(p.audibleFrom(p.notes[1], [](int) { return 0; }), 2.0) &&
				near(p.audibleFrom(p.notes[1], [](int key) { return key; }), 0.5), "only a shared voice waits for the earlier stroke");
			auto legacy = p;
			legacy.notes.resize(1);
			legacy.notes.front().contour.clear();
			legacy.legacyLine = true;
			legacy.curve(LfoPitch) = {{0.0, GestureTargets::travel(LfoPitch, 2.0f)}, {2.0, GestureTargets::travel(LfoPitch, 8.0f)}};
			const double oldPitch = PhraseLine::pitchAt(legacy, legacy.notes.front(), 1.25, 2.0);
			PhraseLine::detach(legacy, 2.0);
			ok &= check(legacy.curve(LfoPitch).empty() && near(oldPitch, PhraseLine::pitchAt(legacy, legacy.notes.front(), 1.25, 2.0), 0.001), "opening an old drawing for editing preserves pitch at nonzero Tune");
			const auto slice = PhraseEdit::copy(p, PhraseEdit::lane(NOTE_LANE), 0.5, 1.5);
			ok &= check(near(slice.notes.front().offset(0.0), 3.0) && near(slice.notes.front().offset(1.0), 9.0), "copy crops the local bend");
			p.notes.clear();
			p.drone = false;
			p.paint = true;
			p.paintStep = 0.5;
			PhraseLine::draw(p, {{0.01, 61.0}, {0.99, 69.0}}, 0.25, scale, 0);
			p.detached = true;
			PhraseLine::draw(p, {{1.02, 62.0}, {1.99, 70.0}}, 0.25, scale, 0);
			p.arrange();
			ok &= check(p.notes.size() == 5 && p.notes[0].start == 0.0 && p.notes[0].end() == 1.0 &&
				p.notes[0].offset(0.49) == p.notes[0].offset(0.25) && p.notes[1].length < 0.25, "one held staircase and four detached dabs");
			for (const auto &n : p.notes)
				ok &= check(scale.has(n.note) && near(std::remainder(n.start, 0.25), 0.0), "on a key and on the grid");
			auto original = std::make_unique<SequencerData>(), loaded = std::make_unique<SequencerData>();
			const PatternId id{3, 0, 2};
			original->setKey(0, 0);
			PhraseLine::tune(p, MusicalScales::all().front(), 0);
			original->phrases.set(id, p);
			original->setKey(2, MusicalScales::usual());
			const auto shifted = original->phrases.edit(id);
			const auto &pentatonic = MusicalScales::all()[MusicalScales::usual()];
			ok &= check(shifted.notes != p.notes, "a different key changes an existing pattern in another scene");
			for (const auto &n : shifted.notes)
			{
				ok &= check(pentatonic.has(n.note - 2), "each attack follows the root");
				for (const auto &point : n.contour)
					ok &= check(pentatonic.has(n.note + static_cast<int>(point.value) - 2), "each legato degree follows the scale");
			}
			loaded->fromXml(*original->toXml());
			loaded->setKey(0, 0);
			const auto read = loaded->phrases.edit(id);
			ok &= check(loaded->rollOf(id) == RollKind::Paint && read == p, "a scene remembers Paint and each articulation");
			auto &steps = loaded->steps(id);
			const auto grid = loaded->trackGrid(id);
			const auto back = RollSwitch::to(RollKind::Steps, &read, steps, grid);
			return check(RollSwitch::to(RollKind::Paint, &back, steps, grid).notes == p.notes, "Paint survives a round trip through steps") && ok;
		}

		bool cycles()
		{
			auto settings = ParameterRegistry::defaults();
			for (const int m : {0, 2})
			{
				const auto prefix = ParameterRegistry::modulePrefix(m);
				settings.values[prefix + "geom"] = static_cast<float>(GEOM_STRING);
				settings.values[prefix + "exciter"] = static_cast<float>(ExciterPluck);
				settings.values[prefix + "string_set"] = static_cast<float>(Tanpura);
				settings.values[prefix + AUTO_TANPURA_ID] = 1.0f;
			}
			settings.values["m3_tanpura_gap1"] = 0.5f;
			settings.values["m3_tanpura_touch4"] = 0.25f;
			auto model = std::make_unique<Model>();
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			const auto seconds = [&](int m, int k) { return model->tanpuraSamples[m][k] / DEFAULT_SAMPLE_RATE; };
			bool ok = check(near(seconds(0, 0), courses::TANPURA_GAPS[0], 0.001) && near(seconds(2, 0), 0.5, 0.001) && near(seconds(2, 3), courses::TANPURA_GAPS[3], 0.001), "each tanpura has its own cycle");
			return check(near(model->tanpuraTouch[2][3], 0.25) && near(model->tanpuraTouch[0][3], courses::TANPURA_TOUCH), "and its own touch") && ok;
		}
	}

	bool RollsTest::run()
	{
		bool ok = lines();
		ok &= events();
		ok &= brushes();
		ok &= switches();
		return cycles() && ok;
	}
}
