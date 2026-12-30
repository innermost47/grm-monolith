// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/scenes/SceneTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/sequencer/PatternBank.h"
#include "core/scenes/SceneBank.h"
#include "core/sequencer/StepEdit.h"
#include "core/sequencer/tracks/TrackBars.h"
#include "core/rolls/PhraseEdit.h"
#include "core/sequencer/SequencerPlayer.h"
#include "models/sequencer/SequencerData.h"
#include "support/stage/LegacySession.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int BAR_LINE = 0;
		constexpr int MID_BAR = SEQ_STEPS / 2;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		int key(int scene) { return SEQ_SCENE_KEY_FIRST + scene; }

		// Gives a scene a recognisable melody: every `stride`-th step on, notes from `firstNote`.
		void writeMelody(SequencerData &data, int scene, int stride, int firstNote)
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				for (int s = 0; s < SEQ_STEPS; ++s)
				{
					auto &step = data.steps({scene, t})[static_cast<size_t>(s)];
					step.gate.store(s % stride == 0);
					step.slide.store(s % (2 * stride) == 0);
					step.velocity.store(0.1f * static_cast<float>(1 + (s + t) % 9));
					step.note.store(firstNote + s + t);
				}
			}
		}

		bool sameScene(const SequencerData &a, int pa, const SequencerData &b, int pb)
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				for (int s = 0; s < SEQ_STEPS; ++s)
				{
					const auto &x = a.steps({pa, t})[static_cast<size_t>(s)];
					const auto &y = b.steps({pb, t})[static_cast<size_t>(s)];
					if (x.gate.load() != y.gate.load() || x.slide.load() != y.slide.load() || x.note.load() != y.note.load() ||
						std::abs(x.velocity.load() - y.velocity.load()) > 1e-6f)
						return false;
				}
			}
			return true;
		}

		bool bankOperations()
		{
			bool ok = check(SceneBank::name(0) == "A1" && SceneBank::name(SEQ_SCENES_PER_BANK + 4) == "B5" &&
								SceneBank::name(SEQ_SCENES - 1) == "D16",
							"64 scenes named A1 to D16");

			auto data = std::make_unique<SequencerData>();
			bool untouched = true;
			for (int p = 0; p < SEQ_SCENES; ++p)
				untouched &= !data->isEdited(p);
			ok &= check(untouched, "a new session holds 64 untouched scenes");

			data->editedScene.store(3);
			data->steps(1)[5].gate.store(true);
			data->transposeTrack(2, 4);
			ok &= check(data->isEdited(3) && !data->isEdited(0) && data->steps({3, 1})[5].gate.load(),
						"the grid's edits change the edited scene only");

			writeMelody(*data, 0, 3, 40);
			SceneBank::paste(*data, 9, SceneBank::copy(*data, 0));
			ok &= check(sameScene(*data, 0, *data, 9), "a pasted scene is the copied one");
			data->steps({9, 0})[0].gate.store(false);
			ok &= check(data->steps({0, 0})[0].gate.load(), "editing the pasted scene leaves its source alone");

			const int first = SceneBank::clone(*data, 0);
			const int second = SceneBank::clone(*data, 0);
			ok &= check(first == 1 && second == 2 && sameScene(*data, 0, *data, 2),
						"a clone goes to the first untouched scene after its source");
			const int last = SceneBank::index(0, SEQ_SCENES_PER_BANK - 1);
			writeMelody(*data, last, 2, 50);
			ok &= check(SceneBank::clone(*data, last) == 4, "a clone from the bank's end goes round to its start");
			for (int s = 0; s < SEQ_SCENES_PER_BANK; ++s)
				writeMelody(*data, SceneBank::index(0, s), 2, 50);
			ok &= check(SceneBank::clone(*data, 0) == -1, "a full bank refuses a clone (no scene overwritten)");

			data->resetScene(9);
			ok &= check(!data->isEdited(9), "a cleared scene is untouched again (notes back to their defaults)");
			return ok;
		}

		constexpr int TRACK = 1;

		// Bars of sixteen steps, each told by its first note.
		std::vector<int> bars(const SequencerData &data)
		{
			std::vector<int> found;
			for (int b = 0; b < TrackBars::count(data, TRACK); ++b)
			{
				const auto &step = data.steps(TRACK)[static_cast<size_t>(b * data.grid().barSteps())];
				found.push_back(step.gate.load() ? step.note.load() : 0);
			}
			return found;
		}

		// Steps go from a bar to another, to another track and to another scene, with what each was set to.
		bool clipboard()
		{
			auto data = std::make_unique<SequencerData>();
			auto &from = data->steps(TRACK)[2];
			from.gate.store(true);
			from.note.store(57);
			from.velocity.store(0.3f);
			from.hardness.store(0.7f);
			from.curves[0].store(0.9f);
			const auto clip = StepEdit::copy(*data, TRACK, {2, 6});
			const auto written = StepEdit::paste(*data, TRACK, SEQ_STEPS + 14, clip);
			const auto &there = data->steps(TRACK)[SEQ_STEPS + 14];
			bool ok = check(written == StepEdit::Stretch{SEQ_STEPS + 14, SEQ_STEPS + 18} && TrackBars::count(*data, TRACK) == 3 && PatternBank::read(there) == PatternBank::read(from), "steps are pasted whole, and the track is made as long as they need");
			ok &= check(TrackBars::count(*data, 0) == 1 && !data->steps(0)[2].gate.load(), "the other tracks are left alone");
			data->curveTargets({0, 0})[0].store(clip.targets[1]);
			data->curveTargets({0, 0})[1].store(clip.targets[0]);
			data->steps(0)[0].curves[2].store(0.2f);
			data->curveTargets({0, 0})[2].store(LfoJaw);
			StepEdit::paste(*data, 0, 0, clip);
			ok &= check(data->steps(0)[0].note.load() == 57 && data->steps(0)[0].curves[1].load() == 0.9f && data->steps(0)[0].curves[2].load() == 0.2f, "on another track, a curve finds the knob it was for");
			StepEdit::silence(*data, TRACK, {0, 4});
			ok &= check(!StepEdit::written(*data, TRACK, {0, SEQ_STEPS}) && from.velocity.load() == 0.3f && StepEdit::written(*data, TRACK, {SEQ_STEPS, 2 * SEQ_STEPS}), "what is cut goes, and nothing else");
			data->selectScene(4);
			StepEdit::paste(*data, TRACK, 0, clip);
			ok &= check(data->steps({4, TRACK})[0].note.load() == 57 && data->steps({4, TRACK})[0].gate.load(), "another scene takes it too");
			const int most = TrackBars::most(*data) * data->grid().barSteps();
			return check(StepEdit::paste(*data, TRACK, most - 1, clip) == StepEdit::Stretch{most - 1, most} && StepEdit::paste(*data, TRACK, most, clip) == StepEdit::Stretch{most, most}, "nothing is written beyond the longest track") && ok;
		}

		bool trackBars()
		{
			using Bars = std::vector<int>;
			auto data = std::make_unique<SequencerData>();
			const auto write = [&](int bar, int note)
			{
				auto &step = data->steps(TRACK)[static_cast<size_t>(bar * SEQ_STEPS)];
				step.gate.store(true);
				step.note.store(note);
			};
			bool ok = check(data->trackGrid(TRACK).count() == SEQ_STEPS && data->grid().barCount() == 1, "a track starts with one bar");
			write(0, 50);
			TrackBars::set(*data, TRACK, 2);
			ok &= check(bars(*data) == Bars{50, 0} && data->trackGrid(TRACK).count() == 2 * SEQ_STEPS, "a bar is added, empty");
			ok &= check(TrackBars::count(*data, 0) == 1, "the other tracks keep theirs");
			write(1, 60);
			TrackBars::set(*data, TRACK, 1);
			ok &= check(bars(*data) == Bars{50}, "a bar is left out");
			TrackBars::set(*data, TRACK, 2);
			ok &= check(bars(*data) == Bars{50, 60}, "and comes back with its steps");
			data->steps(0)[SEQ_STEPS].gate.store(true);
			ok &= check(TrackBars::repeat(*data, TRACK, 0) == 1 && bars(*data) == Bars{50, 50, 60} && data->steps(0)[SEQ_STEPS].gate.load(), "a bar is repeated right after itself, on its track alone");
			TrackBars::remove(*data, TRACK, 0);
			ok &= check(bars(*data) == Bars{50, 60}, "a bar is removed, the next ones come closer");
			SceneBank::paste(*data, 5, SceneBank::copy(*data, 0));
			ok &= check(data->trackGrid({5, TRACK}).barCount() == 2 && data->trackGrid({5, 0}).barCount() == 1 && data->steps({5, TRACK})[SEQ_STEPS].note.load() == 60 && data->grid(6).barCount() == 1, "a copied scene has its bars");

			auto found = std::make_unique<SequencerData>();
			found->fromXml(*data->toXml());
			ok &= check(bars(*found) == Bars{50, 60} && TrackBars::count(*found, 0) == 1, "the session keeps them");

			TrackBars::set(*found, TRACK, 3);
			ok &= check(bars(*found) == Bars{50, 60, 50}, "the removed bar returns after the others, even after reopening");

			const auto grid = data->trackGrid(TRACK);
			const auto notes = PhraseEdit::notesOf(data->steps(TRACK), grid, 4.0 * grid.sceneQuarters());
			ok &= check(notes.size() == 8 && notes[1].note == 60 && notes[1].start == grid.barQuarters() && notes[2].start == 2.0 * grid.barQuarters(), "a phrase takes the notes of every bar");

			TrackBars::set(*data, 0, 3);
			ok &= check(data->grid().barCount() == 6, "three bars and two: the scene starts again after six");
			TrackBars::set(*data, 0, 1);
			TrackBars::set(*data, TRACK, SEQ_MAX_BARS + 1);
			ok &= check(TrackBars::count(*data, TRACK) == SEQ_MAX_BARS && TrackBars::repeat(*data, TRACK, 0) == 0, "eight bars at the most");
			data->setTiming({120.0f, static_cast<std::int16_t>(SequencerGrid::signature(4, 4)), true}); // twelve steps a bar
			const auto triplets = data->trackGrid(TRACK);
			ok &= check(triplets.count() == 96 && triplets.pageEnd(0) == 12, "a page never holds two bars");
			ok &= check(triplets.pageCount() == 8 && triplets.pageStart(3) == 36 && triplets.pageOf(35) == 2 && triplets.pageOf(36) == 3, "and each is found");
			for (int b = 0; b < SEQ_MAX_BARS; ++b)
				TrackBars::remove(*data, TRACK, 0);
			return ok & check(TrackBars::count(*data, TRACK) == 1, "one bar at the least");
		}

		bool sessionKeepsScenes()
		{
			auto data = std::make_unique<SequencerData>();
			writeMelody(*data, 0, 2, 40);
			writeMelody(*data, 17, 3, 45);
			writeMelody(*data, SEQ_SCENES - 1, 5, 50);
			data->tracks[2].mute.store(true);
			data->editedScene.store(17);

			const auto xml = data->toXml();
			int written = 0;
			for (auto *child : xml->getChildWithTagNameIterator("PATTERN"))
				written += child != nullptr ? 1 : 0;
			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*xml);
			bool same = true;
			for (int p = 0; p < SEQ_SCENES; ++p)
				same &= sameScene(*data, p, *copy, p);
			bool ok = check(same, "every scene is saved with the session");
			ok &= check(written == 3, "only the edited scenes are written");
			ok &= check(copy->editedScene.load() == 17 && copy->tracks[2].mute.load(), "the edited scene and the mixer are restored");

			auto older = std::make_unique<SequencerData>();
			older->fromXml(*LegacySession::sequencerXml(*data, true)); // the edited scene (17), as saved before P
			bool othersUntouched = true;
			for (int p = 1; p < SEQ_SCENES; ++p)
				othersUntouched &= !older->isEdited(p);
			ok &= check(sameScene(*data, 17, *older, 0) && othersUntouched && older->tracks[2].mute.load(),
						"a session from before the bank is read into A1");
			return ok;
		}

		// The scene each step plays, through the sequencer player in a MIDI mode.
		struct Launch
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			PatternCue cue{*data};
			SequencerPlayer player{cue};

			Launch() { engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE); }
			int play(int step, bool scenesMode)
			{
				player.playStep(*data, *engine, {0, step, step * SEQ_STEP_IN_QUARTERS}, scenesMode);
				return data->playingScene.load();
			}
			void keyDown(int note) { player.sceneKey(note, true, *engine); }
			void keyUp(int note) { player.sceneKey(note, false, *engine); }
		};

		bool keysLaunchScenes()
		{
			Launch l;
			l.keyDown(key(2));
			bool ok = check(l.play(MID_BAR, true) == 2, "a key pressed mid-bar launches its scene at the next step");
			ok &= check(l.play(BAR_LINE, true) == 2 && l.play(MID_BAR, true) == 2, "the launched scene keeps playing");

			l.keyDown(key(7));
			ok &= check(l.play(MID_BAR, true) == 7, "a second key launches its scene without waiting for the bar line");
			ok &= check(l.play(BAR_LINE, true) == 7, "the last key pressed keeps playing");

			l.keyUp(key(2));
			ok &= check(l.play(MID_BAR + 1, true) == 7, "letting go a key that is not playing changes nothing");
			l.keyUp(key(7));
			ok &= check(l.play(MID_BAR + 2, true) == -1, "letting go the playing scene's key stops it at once");
			ok &= check(l.play(BAR_LINE, true) == -1, "no key held: nothing starts at the bar line");

			l.keyDown(key(4));
			l.keyDown(key(9));
			l.play(BAR_LINE, true);
			l.keyUp(key(9));
			ok &= check(l.play(MID_BAR, true) == 4 && l.play(BAR_LINE, true) == 4,
						"let go, the previous held key takes over at the next step");

			Launch outside;
			outside.keyDown(SEQ_SCENE_KEY_FIRST - 1);
			outside.keyDown(SEQ_SCENE_KEY_FIRST + SEQ_SCENES);
			ok &= check(outside.play(BAR_LINE, true) == -1, "the keys outside C1 to D#6 launch nothing");
			outside.keyDown(key(SEQ_SCENES - 1));
			ok &= check(outside.play(BAR_LINE, true) == SEQ_SCENES - 1, "D#6 launches D16");
			return ok;
		}

		bool heldSceneTiming()
		{
			Launch l;
			const auto press = [&](bool down)
			{
				l.player.sceneKey(key(2), down, *l.data, *l.engine);
			};
			const auto step = [&](int grid, int position)
			{
				return l.play(grid, true) == 2 && l.data->currentStep.load() == position;
			};
			press(true);
			bool continuous = true;
			for (int i = 0; i < 2 * SEQ_STEPS; ++i)
				continuous &= step((MID_BAR + i) % SEQ_STEPS, i % SEQ_STEPS);
			bool ok = check(continuous, "a held key plays two complete cycles from a mid-bar start");
			press(false);
			press(true);
			ok &= check(step(0, 0), "a new attack starts at the first step");
			press(true);
			ok &= check(step(1, 1), "a duplicate note-on while held does not replay the first step");
			press(false);
			press(true);
			ok &= check(step(2, 0) && step(3, 1), "a real note-off/on pair retriggers at the same boundary");
			l.player.transportStopped(*l.data, *l.engine);
			ok &= check(step(0, 0), "a key held across a transport restart starts from the first step");
			press(false);
			ok &= check(l.play(1, true) == -1, "key release stops playback");
			l.data->liveMode.store(true);
			l.data->editedScene.store(4);
			press(true);
			press(false);
			ok &= check(l.play(MID_BAR, true) == 4 && step(0, 0) && step(1, 1),
						"Live still queues a momentary launch for the next bar");
			return ok;
		}

		// Each track turns on its own bars.
		bool polymeter()
		{
			Launch l;
			TrackBars::set(*l.data, 0, 2);
			TrackBars::set(*l.data, 2, 3);
			bool ok = true;
			for (int bar = 0; bar < 7; ++bar)
			{
				l.player.schedule({true, 0, 120, l.data->grid(0)}, DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, false);
				l.play(bar % 6 * SEQ_STEPS + 3, false);
				ok &= l.data->stepOf(0) == bar % 2 * SEQ_STEPS + 3 && l.data->stepOf(1) == 3 && l.data->stepOf(2) == bar % 3 * SEQ_STEPS + 3;
			}
			return check(ok, "tracks of one, two and three bars each turn on their own");
		}

		bool barsLaunch()
		{
			Launch l;
			TrackBars::set(*l.data, 0, 2);
			l.data->liveMode.store(true);
			l.player.schedule({true, 0, 120, l.data->grid(0)}, DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, false);
			l.play(0, false);
			l.data->tracks[2].requested.store(false);
			l.data->livePendingScene.store(1);
			bool ok = check(l.play(MID_BAR, false) == 0 && l.data->tracks[2].running.load(), "asked for within a bar: nothing changes yet");
			ok &= check(l.play(SEQ_STEPS, false) == 1 && l.data->currentStep.load() == 0 && !l.data->tracks[2].running.load(), "at the next bar, in the middle of a scene, the new one starts from its first step");
			return ok;
		}

		bool notesModePlaysEditedScene()
		{
			Launch l;
			l.data->editedScene.store(5);
			l.keyDown(key(2));
			bool ok = check(l.play(BAR_LINE, false) == 5 && l.play(MID_BAR, false) == 5,
							"in the notes' mode the edited scene plays, whatever the keys");
			l.data->editedScene.store(6);
			ok &= check(l.play(MID_BAR + 1, false) == 6, "choosing another scene to edit plays it from the next step");
			return ok;
		}
	}

	bool SceneTest::run()
	{
		bool ok = bankOperations();
		ok &= trackBars();
		ok &= clipboard();
		ok &= polymeter();
		ok &= sessionKeepsScenes();
		ok &= keysLaunchScenes();
		ok &= heldSceneTiming();
		ok &= barsLaunch();
		ok &= notesModePlaysEditedScene();
		return ok;
	}
}
