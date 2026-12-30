// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/PatternTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/Engine.h"
#include "core/sequencer/PatternBank.h"
#include "core/rolls/PhraseEdit.h"
#include "core/scenes/SceneBank.h"
#include "core/sequencer/SequencerPlayer.h"
#include "core/sequencer/tracks/TrackBars.h"
#include "support/measure/AllocationTracker.h"
#include "support/stage/PhraseStage.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int TRACK = 1, MID_BAR = SEQ_STEPS / 2;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		void write(SequencerData &data, PatternId id, int step, int note)
		{
			auto &one = data.steps(id)[static_cast<std::size_t>(step)];
			one.gate.store(true);
			one.note.store(note);
		}

		bool eachIsItsOwn()
		{
			auto data = std::make_unique<SequencerData>();
			bool ok = check(PatternId::at(PatternId{63, 5, 7}.index()) == PatternId{63, 5, 7} && !PatternId{}.valid() && !PatternId::at(-1).valid(), "a pattern has one number, and gets it back");
			write(*data, {0, TRACK}, 0, 60);
			data->choose({0, TRACK, 3});
			ok &= check(!data->isEdited(PatternId{0, TRACK, 3}) && !data->steps(TRACK)[0].gate.load(), "another pattern of the track is blank");
			write(*data, data->shown(TRACK), 2, 62);
			TrackBars::set(*data, TRACK, 3);
			data->curveTargets(TRACK)[0].store(LfoJaw);
			ok &= check(TrackBars::count(*data, TRACK) == 3 && data->trackGrid({0, TRACK}).barCount() == 1 && data->curveTargets({0, TRACK})[0].load() != LfoJaw &&
				!data->steps({0, TRACK})[2].gate.load() && data->shown(0).pattern == 0, "its steps, its bars and its curves are its own, the other tracks stay on theirs");
			ok &= check(data->grid(0).barCount() == 3, "a scene lasts as long as the patterns it plays");
			data->selectScene(5);
			const bool first = data->shown(TRACK) == PatternId{5, TRACK, 0};
			data->choose({5, TRACK, 1});
			data->selectScene(0);
			ok &= check(first && data->shown(TRACK) == PatternId{0, TRACK, 3} && data->chosen(5, TRACK).pattern == 1, "a scene finds again the patterns that were chosen there");

			const PatternId from{0, TRACK, 3}, there{5, 2, 6};
			PatternBank::paste(*data, there, PatternBank::copy(*data, from));
			ok &= check(PatternSnapshot::same(PatternBank::copy(*data, there), PatternBank::copy(*data, from)) && data->steps(there)[2].note.load() == 62, "one is pasted on another track, in another scene");
			ok &= check(PatternBank::cloneTarget(*data, from) == PatternId{0, TRACK, 4} && PatternBank::cloneTarget(*data, {0, TRACK, 7}) == PatternId{0, TRACK, 1}, "a clone goes to the next one that is blank");
			data->resetPattern(from);
			ok &= check(!data->isEdited(from) && data->isEdited(PatternId{0, TRACK, 0}) && data->isEdited(there), "one is cleared alone");
			const auto copied = SceneBank::copy(*data, 5);
			SceneBank::paste(*data, 9, copied);
			return check(data->steps({9, 2, 6})[2].gate.load() && data->chosen(9, TRACK).pattern == 1, "a copied scene brings all its patterns, and which ones it plays") && ok;
		}

		struct Launch
		{
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			PatternCue cue{*data};
			SequencerPlayer player{cue};
			std::size_t allocated = 0;

			Launch() { engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE); }
			// The step of the song, sixteen a bar.
			void play(int step)
			{
				AllocationTracker::begin();
				player.playStep(*data, *engine, {0, step % cue.grid(0).count(), step * SEQ_STEP_IN_QUARTERS}, false);
				allocated += AllocationTracker::end();
			}
		};

		bool atTheNextBar()
		{
			Launch l;
			auto &data = *l.data;
			l.play(0);
			data.choose({0, TRACK, 1});
			l.player.followPatterns(data, *l.engine, 0.1);
			bool immediate = data.heardOn(TRACK).pattern == 1 && data.heardOn(0).pattern == 0;
			data.choose({0, TRACK, 0});
			l.play(1);
			immediate &= data.heardOn(TRACK).pattern == 0;
			data.liveMode.store(true);
			data.patterns.write({0, 0}).bars.store(2);
			data.patterns.write({0, TRACK, 2}).bars.store(3);
			for (int s = 0; s <= SEQ_STEPS + MID_BAR; ++s)
				l.play(s);
			data.choose({0, TRACK, 2});
			l.play(SEQ_STEPS + MID_BAR + 1);
			bool ok = check(immediate, "outside Live the clicked pattern plays in the next block");
			ok &= check(data.heardOn(TRACK) == PatternId{0, TRACK, 0} && data.hears(data.shown(TRACK)) && data.stepOf(TRACK) == MID_BAR + 1, "chosen within a bar, it waits");
			for (int s = MID_BAR + 2; s <= SEQ_STEPS; ++s)
				l.play(SEQ_STEPS + s);
			ok &= check(data.hears(data.shown(TRACK)) && data.stepOf(TRACK) == 0 && l.cue.origin(TRACK) == 2 * SEQ_STEPS * SEQ_STEP_IN_QUARTERS, "at the next bar it plays, from its first step");
			ok &= check(data.heardOn(0) == PatternId{0, 0, 0} && data.stepOf(0) == 0 && l.cue.origin(0) == 0.0, "the other tracks go on where they are");
			bool turns = true;
			for (int bar = 3; bar < 9; ++bar)
			{
				l.play(bar * SEQ_STEPS + 5);
				turns &= data.stepOf(TRACK) == (bar - 2) % 3 * SEQ_STEPS + 5 && data.stepOf(0) == bar % 2 * SEQ_STEPS + 5;
			}
			ok &= check(turns, "then each turns on its own bars");
			l.play(5);
			ok &= check(data.stepOf(TRACK) == 5 && l.cue.origin(TRACK) == 0.0, "a song that goes back finds it at its start");
			data.choose({0, 3, 7}); // nobody ever wrote there
			for (int s = 0; s < 2 * SEQ_STEPS; ++s)
				l.play(s);
			ok &= check(data.heardOn(3).pattern == 7 && l.allocated == 0, "a blank one plays in silence, and makes no room for itself");
			l.cue.enter(-1);
			return check(!data.heardOn(0).valid() && data.stepOf(0) == -1, "at rest nothing is heard") && ok;
		}

		bool withPhrases()
		{
			PhraseStage stage("Piano", true);
			Phrase one;
			one.enabled = true;
			PhraseEdit::resize(one, 4.0);
			auto other = one;
			one.notes = {{0.0, 4.0, 48, 0.8f}};
			other.notes = {{1.0, 0.5, 72, 0.8f}};
			stage.data->phrases.set({0, 0}, one);
			stage.data->phrases.set({0, 0, 1}, other);
			stage.play(0.0, 4.0, 480);
			stage.data->liveMode.store(true);
			stage.data->choose({0, 0, 1});
			stage.cue.turn(3.0, false);
			stage.play(4.0, 2.0, 480);
			bool ok = check(std::abs(stage.data->phrasePositions[0].load() - 2.0) < 0.05 && stage.data->heardOn(0).pattern == 0, "a phrase goes on until the bar");
			stage.cue.turn(6.0, true);
			stage.play(6.0, 0.5, 480, true);
			ok &= check(std::abs(stage.data->phrasePositions[0].load() - 0.5) < 0.05 && stage.data->heardOn(0).pattern == 1 && stage.allocations == 0, "the next one starts from its beginning, wherever the song is");
			const auto loudest = [](const std::vector<float> &sound)
			{
				float most = 0.0f;
				for (const float x : sound)
					most = std::max(most, std::abs(x));
				return most;
			};
			const float before = loudest(stage.play(6.5, 0.5, 480)), struck = loudest(stage.play(7.0, 0.5, 480));
			return check(struck > 4.0f * before, "its notes are struck, the ones of the other are let go") && ok;
		}

		bool sessions()
		{
			auto data = std::make_unique<SequencerData>();
			write(*data, {0, 0}, 0, 50);
			const auto plain = data->toXml();
			const bool asBefore = plain->toString().indexOf(" pattern=") < 0 && plain->toString().indexOf("chosen=") < 0;
			bool ok = check(asBefore, "a session that has none is written as it always was");
			write(*data, {0, TRACK, 4}, 3, 55);
			data->patterns.write({0, TRACK, 4}).bars.store(2);
			Phrase phrase;
			phrase.enabled = true;
			phrase.notes = {{0.0, 1.0, 64, 0.5f}};
			data->phrases.set({2, 3, 7}, phrase);
			data->choose({0, TRACK, 4});
			data->choose({7, 0, 2});
			auto back = std::make_unique<SequencerData>();
			back->choose({3, 3, 3});
			back->fromXml(*data->toXml());
			ok &= check(back->steps({0, TRACK, 4})[3].note.load() == 55 && back->trackGrid({0, TRACK, 4}).barCount() == 2 && back->phrases.get({2, 3, 7}) && *back->phrases.get({2, 3, 7}) == phrase, "a session keeps every pattern");
			ok &= check(back->shown(TRACK).pattern == 4 && back->chosen(7, 0).pattern == 2 && back->chosen(3, 3).pattern == 0, "and which ones are chosen, even in a scene that is blank");
			back->fromXml(*plain);
			return check(back->steps({0, 0})[0].gate.load() && back->shown(TRACK).pattern == 0 && !back->isEdited(PatternId{0, TRACK, 4}), "one from before them opens as it was") && ok;
		}
	}

	bool PatternTest::run()
	{
		bool ok = eachIsItsOwn();
		ok &= atTheNextBar();
		ok &= withPhrases();
		ok &= sessions();
		return ok;
	}
}
