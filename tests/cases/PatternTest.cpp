// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PatternTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/PatternBank.h"
#include "core/PatternPages.h"
#include "core/PhraseEdit.h"
#include "core/SequencerPlayer.h"
#include "models/SequencerData.h"
#include "support/LegacySession.h"
#include "support/TestConstants.hpp"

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

		int key(int pattern) { return SEQ_PATTERN_KEY_FIRST + pattern; }

		// Gives a pattern a recognisable melody: every `stride`-th step on, notes from `firstNote`.
		void writeMelody(SequencerData &data, int pattern, int stride, int firstNote)
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				for (int s = 0; s < SEQ_STEPS; ++s)
				{
					auto &step = data.steps(pattern, t)[static_cast<size_t>(s)];
					step.gate.store(s % stride == 0);
					step.slide.store(s % (2 * stride) == 0);
					step.velocity.store(0.1f * static_cast<float>(1 + (s + t) % 9));
					step.note.store(firstNote + s + t);
				}
			}
		}

		bool samePattern(const SequencerData &a, int pa, const SequencerData &b, int pb)
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
			{
				for (int s = 0; s < SEQ_STEPS; ++s)
				{
					const auto &x = a.steps(pa, t)[static_cast<size_t>(s)];
					const auto &y = b.steps(pb, t)[static_cast<size_t>(s)];
					if (x.gate.load() != y.gate.load() || x.slide.load() != y.slide.load() || x.note.load() != y.note.load() ||
						std::abs(x.velocity.load() - y.velocity.load()) > 1e-6f)
						return false;
				}
			}
			return true;
		}

		bool bankOperations()
		{
			bool ok = check(PatternBank::name(0) == "A1" && PatternBank::name(SEQ_PATTERNS_PER_BANK + 4) == "B5" &&
								PatternBank::name(SEQ_PATTERNS - 1) == "D16",
							"64 patterns named A1 to D16");

			auto data = std::make_unique<SequencerData>();
			bool untouched = true;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				untouched &= !data->isEdited(p);
			ok &= check(untouched, "a new session holds 64 untouched patterns");

			data->editedPattern.store(3);
			data->steps(1)[5].gate.store(true);
			data->transposeTrack(2, 4);
			ok &= check(data->isEdited(3) && !data->isEdited(0) && data->steps(3, 1)[5].gate.load(),
						"the grid's edits change the edited pattern only");

			writeMelody(*data, 0, 3, 40);
			PatternBank::paste(*data, 9, PatternBank::copy(*data, 0));
			ok &= check(samePattern(*data, 0, *data, 9), "a pasted pattern is the copied one");
			data->steps(9, 0)[0].gate.store(false);
			ok &= check(data->steps(0, 0)[0].gate.load(), "editing the pasted pattern leaves its source alone");

			const int first = PatternBank::clone(*data, 0);
			const int second = PatternBank::clone(*data, 0);
			ok &= check(first == 1 && second == 2 && samePattern(*data, 0, *data, 2),
						"a clone goes to the first untouched pattern after its source");
			const int last = PatternBank::index(0, SEQ_PATTERNS_PER_BANK - 1);
			writeMelody(*data, last, 2, 50);
			ok &= check(PatternBank::clone(*data, last) == 4, "a clone from the bank's end goes round to its start");
			for (int s = 0; s < SEQ_PATTERNS_PER_BANK; ++s)
				writeMelody(*data, PatternBank::index(0, s), 2, 50);
			ok &= check(PatternBank::clone(*data, 0) == -1, "a full bank refuses a clone (no pattern overwritten)");

			data->resetPattern(9);
			ok &= check(!data->isEdited(9), "a cleared pattern is untouched again (notes back to their defaults)");
			return ok;
		}

		// Bars of sixteen steps, each told by its first note.
		std::vector<int> bars(const SequencerData &data)
		{
			std::vector<int> found;
			for (int b = 0; b < data.grid().barCount(); ++b)
			{
				const auto &step = data.steps(1)[static_cast<size_t>(b * data.grid().barSteps())];
				found.push_back(step.gate.load() ? step.note.load() : 0);
			}
			return found;
		}

		bool pages()
		{
			auto data = std::make_unique<SequencerData>();
			const auto write = [&](int bar, int note)
			{
				auto &step = data->steps(1)[static_cast<size_t>(bar * SEQ_STEPS)];
				step.gate.store(true);
				step.note.store(note);
			};
			bool ok = check(data->grid().count() == SEQ_STEPS && data->grid().barCount() == 1, "a pattern starts with one bar");
			write(0, 50);
			ok &= check(PatternPages::add(*data) == 1 && bars(*data) == std::vector<int>{50, 0} && data->grid().count() == 2 * SEQ_STEPS, "a bar is added, empty");
			write(1, 60);
			ok &= check(PatternPages::repeat(*data, 0) == 1 && bars(*data) == std::vector<int>{50, 50, 60}, "a bar is repeated right after itself");
			PatternPages::remove(*data, 0);
			ok &= check(bars(*data) == std::vector<int>{50, 60}, "a bar is removed, the next ones come closer");
			PatternBank::paste(*data, 5, PatternBank::copy(*data, 0));
			ok &= check(data->grid(5).barCount() == 2 && data->steps(5, 1)[SEQ_STEPS].note.load() == 60 && data->grid(6).barCount() == 1, "a copied pattern has its bars");

			auto found = std::make_unique<SequencerData>();
			found->fromXml(*data->toXml());
			ok &= check(bars(*found) == std::vector<int>{50, 60}, "the session keeps them");

			const auto grid = data->grid();
			const auto notes = PhraseEdit::notesOf(data->steps(1), grid, 4.0 * grid.patternQuarters());
			ok &= check(notes.size() == 8 && notes[1].note == 60 && notes[1].start == grid.barQuarters() && notes[2].start == 2.0 * grid.barQuarters(), "a phrase takes the notes of every bar");

			while (PatternPages::canAdd(*data))
				PatternPages::add(*data);
			ok &= check(data->grid().barCount() == SEQ_MAX_BARS && PatternPages::add(*data) == SEQ_MAX_BARS - 1, "eight bars at the most");
			data->setTiming({120.0f, static_cast<std::int16_t>(SequencerGrid::signature(4, 4)), true}); // twelve steps a bar
			ok &= check(data->grid().count() == 96 && data->grid().pageEnd(0) == 12, "a page never holds two bars");
			while (PatternPages::canRemove(*data))
				PatternPages::remove(*data, 0);
			data->steps(1)[0].gate.store(false);
			ok &= check(data->grid().barCount() == 1, "one bar at the least");
			return ok;
		}

		bool sessionKeepsPatterns()
		{
			auto data = std::make_unique<SequencerData>();
			writeMelody(*data, 0, 2, 40);
			writeMelody(*data, 17, 3, 45);
			writeMelody(*data, SEQ_PATTERNS - 1, 5, 50);
			data->tracks[2].mute.store(true);
			data->editedPattern.store(17);

			const auto xml = data->toXml();
			int written = 0;
			for (auto *child : xml->getChildWithTagNameIterator("PATTERN"))
				written += child != nullptr ? 1 : 0;
			auto copy = std::make_unique<SequencerData>();
			copy->fromXml(*xml);
			bool same = true;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				same &= samePattern(*data, p, *copy, p);
			bool ok = check(same, "every pattern is saved with the session");
			ok &= check(written == 3, "only the edited patterns are written");
			ok &= check(copy->editedPattern.load() == 17 && copy->tracks[2].mute.load(), "the edited pattern and the mixer are restored");

			auto older = std::make_unique<SequencerData>();
			older->fromXml(*LegacySession::sequencerXml(*data, true)); // the edited pattern (17), as saved before P
			bool othersUntouched = true;
			for (int p = 1; p < SEQ_PATTERNS; ++p)
				othersUntouched &= !older->isEdited(p);
			ok &= check(samePattern(*data, 17, *older, 0) && othersUntouched && older->tracks[2].mute.load(),
						"a session from before the bank is read into A1");
			return ok;
		}

		// The pattern each step plays, through the sequencer player in a MIDI mode.
		struct Launch
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			SequencerPlayer player;

			Launch() { engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE); }
			int play(int step, bool patternsMode)
			{
				player.playStep(*data, *engine, step, patternsMode);
				return data->playingPattern.load();
			}
			void keyDown(int note) { player.patternKey(note, true, *engine); }
			void keyUp(int note) { player.patternKey(note, false, *engine); }
		};

		bool keysLaunchPatterns()
		{
			Launch l;
			l.keyDown(key(2));
			bool ok = check(l.play(MID_BAR, true) == 2, "a key pressed mid-bar launches its pattern at the next step");
			ok &= check(l.play(BAR_LINE, true) == 2 && l.play(MID_BAR, true) == 2, "the launched pattern keeps playing");

			l.keyDown(key(7));
			ok &= check(l.play(MID_BAR, true) == 7, "a second key launches its pattern without waiting for the bar line");
			ok &= check(l.play(BAR_LINE, true) == 7, "the last key pressed keeps playing");

			l.keyUp(key(2));
			ok &= check(l.play(MID_BAR + 1, true) == 7, "letting go a key that is not playing changes nothing");
			l.keyUp(key(7));
			ok &= check(l.play(MID_BAR + 2, true) == -1, "letting go the playing pattern's key stops it at once");
			ok &= check(l.play(BAR_LINE, true) == -1, "no key held: nothing starts at the bar line");

			l.keyDown(key(4));
			l.keyDown(key(9));
			l.play(BAR_LINE, true);
			l.keyUp(key(9));
			ok &= check(l.play(MID_BAR, true) == 4 && l.play(BAR_LINE, true) == 4,
						"let go, the previous held key takes over at the next step");

			Launch outside;
			outside.keyDown(SEQ_PATTERN_KEY_FIRST - 1);
			outside.keyDown(SEQ_PATTERN_KEY_FIRST + SEQ_PATTERNS);
			ok &= check(outside.play(BAR_LINE, true) == -1, "the keys outside C1 to D#6 launch nothing");
			outside.keyDown(key(SEQ_PATTERNS - 1));
			ok &= check(outside.play(BAR_LINE, true) == SEQ_PATTERNS - 1, "D#6 launches D16");
			return ok;
		}

		bool heldPatternTiming()
		{
			Launch l;
			const auto press = [&](bool down)
			{
				l.player.patternKey(key(2), down, *l.data, *l.engine);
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
			l.data->editedPattern.store(4);
			press(true);
			press(false);
			ok &= check(l.play(MID_BAR, true) == 4 && step(0, 0) && step(1, 1),
						"Live still queues a momentary launch for the next bar");
			return ok;
		}

		bool barsLaunch()
		{
			Launch l;
			l.data->patterns[0].bars.store(2);
			l.data->liveMode.store(true);
			l.player.schedule({true, 0, 120, l.data->grid(0)}, DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE, false);
			l.play(0, false);
			l.data->tracks[2].requested.store(false);
			l.data->livePendingPattern.store(1);
			bool ok = check(l.play(MID_BAR, false) == 0 && l.data->tracks[2].running.load(), "asked for within a bar: nothing changes yet");
			ok &= check(l.play(SEQ_STEPS, false) == 1 && l.data->currentStep.load() == 0 && !l.data->tracks[2].running.load(), "at the next bar, in the middle of a pattern, the new one starts from its first step");
			return ok;
		}

		bool notesModePlaysEditedPattern()
		{
			Launch l;
			l.data->editedPattern.store(5);
			l.keyDown(key(2));
			bool ok = check(l.play(BAR_LINE, false) == 5 && l.play(MID_BAR, false) == 5,
							"in the notes' mode the edited pattern plays, whatever the keys");
			l.data->editedPattern.store(6);
			ok &= check(l.play(MID_BAR + 1, false) == 6, "choosing another pattern to edit plays it from the next step");
			return ok;
		}
	}

	bool PatternTest::run()
	{
		bool ok = bankOperations();
		ok &= pages();
		ok &= sessionKeepsPatterns();
		ok &= keysLaunchPatterns();
		ok &= heldPatternTiming();
		ok &= barsLaunch();
		ok &= notesModePlaysEditedPattern();
		return ok;
	}
}
