// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/sequencer/QuantizeTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseTake.h"
#include "core/sequencer/Quantizer.h"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double LEAST = 1e-7; // quarter notes

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}
		bool near(double a, double b, double by = LEAST) { return std::abs(a - b) < by; }

		Phrase phraseOf(Phrase::Notes notes, double length = 16.0)
		{
			Phrase phrase;
			phrase.enabled = phrase.chords = true;
			phrase.length = phrase.loopEnd = length;
			phrase.notes = std::move(notes);
			phrase.arrange();
			return phrase;
		}

		Phrase fitted(Phrase phrase, const Quantize &grid)
		{
			phrase.quantize = grid;
			Quantizer::fit(phrase);
			phrase.arrange();
			return phrase;
		}

		bool sameNotes(const Phrase::Notes &a, const Phrase::Notes &b)
		{
			return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto &x, const auto &y)
			{
				return x.note == y.note && x.velocity == y.velocity && near(x.start, y.start) && near(x.length, y.length) && x.placed == y.placed && x.tied == y.tied;
			});
		}

		// Four bars of eighths, as a hand: each a little early or late, some held into the next one.
		Phrase::Notes hand()
		{
			Phrase::Notes notes;
			for (int i = 0; i < 32; ++i)
			{
				const double off = 0.06 * std::sin(1.7 * i + 0.4), length = 0.5 + 0.12 * std::sin(2.9 * i);
				notes.push_back({std::max(0.0, 0.5 * i + off), length, 60 + i % 7, 0.5f + 0.01f * static_cast<float>(i)});
			}
			notes.back().length = 0.2;
			return notes;
		}

		bool grid()
		{
			Quantize straight, triplets, swung;
			straight.grid = triplets.grid = swung.grid = 0.5;
			triplets.triplets = true;
			triplets.swing = 0.7f; // means nothing there
			swung.swing = 2.0f / 3.0f;
			bool ok = check(near(Quantizer::nearest(straight, 1.24), 1.0) && near(Quantizer::nearest(straight, 1.26), 1.5), "an eighth is half a quarter");
			ok &= check(near(Quantizer::nearest(triplets, 0.3), 1.0 / 3.0) && near(Quantizer::nearest(triplets, 1.6), 5.0 / 3.0), "three of them in the time of two");
			ok &= check(near(Quantizer::nearest(swung, 0.5), 2.0 / 3.0, 1e-6) && near(Quantizer::nearest(swung, 0.3), 0.0) && near(Quantizer::nearest(swung, 1.9), 2.0), "a swing moves the second of each pair");
			return ok;
		}

		bool reversible()
		{
			const auto played = phraseOf(hand());
			Quantize to;
			to.grid = 0.5;
			const auto whole = fitted(played, to);
			bool ok = true;
			for (const auto &n : whole.notes)
				ok &= near(std::remainder(n.start, 0.5), 0.0);
			ok = check(ok, "at full strength every note starts on the grid");

			to.strength = 0.6f;
			const auto partly = fitted(whole, to);
			bool share = partly.notes.size() == played.notes.size();
			for (std::size_t i = 0; share && i < played.notes.size(); ++i)
				share = near(partly.notes[i].start - whole.notes[i].start, 0.4 * (played.notes[i].start - whole.notes[i].start), 1e-6);
			ok &= check(share, "a part of the way leaves the rest of the hand's own time");

			auto wandering = partly;
			for (const auto &[grid, strength, swing, triplets, ends] : {std::tuple{1.0, 1.0f, 0.5f, false, true}, {0.25, 0.3f, 0.7f, false, false}, {0.5, 0.8f, 0.5f, true, true}})
				wandering = fitted(wandering, {grid, triplets, strength, swing, ends});
			ok &= check(sameNotes(fitted(wandering, to).notes, partly.notes) && sameNotes(fitted(partly, to).notes, partly.notes), "one grid after another, only the last one counts");
			ok &= check(sameNotes(fitted(wandering, {}).notes, played.notes), "without a grid, what was played is back");
			return ok;
		}

		bool ends()
		{
			// The first slides into the second, which stops before the third.
			const auto played = phraseOf({{0.05, 1.03, 60, 0.7f}, {0.95, 0.8, 62, 0.7f}, {2.04, 0.96, 64, 0.7f}});
			Quantize to;
			to.grid = 1.0;
			const auto follow = fitted(played, to);
			const double slide = follow.notes[0].end() - follow.notes[1].start, rest = follow.notes[2].start - follow.notes[1].end();
			bool ok = check(slide > 0.05 && slide < 0.2 && rest > 0.2 && rest < 0.35, "what slid still slides, what was apart stays apart");
			to.ends = true;
			const auto squared = fitted(played, to);
			ok &= check(near(squared.notes[0].end(), 1.0) && near(squared.notes[1].end(), 2.0) && near(squared.notes[2].end(), 3.0), "the ends go to the grid too when it is asked");
			const auto tiny = fitted(phraseOf({{0.45, 0.04, 60, 0.7f}}), to);
			ok &= check(near(tiny.notes[0].start, 0.0) && near(tiny.notes[0].length, 1.0), "a short stroke is never left without a length");
			return ok;
		}

		// The first note of a phrase is often played a little before the loop turns.
		bool early()
		{
			auto tail = PhraseNote{0.0, 0.6, 60, 0.7f};
			tail.tied = true;
			const auto held = phraseOf({tail, {15.92, 0.08, 60, 0.7f}}), brief = phraseOf({{15.92, 0.05, 60, 0.7f}});
			Quantize to;
			to.grid = 0.25;
			const auto one = fitted(held, to);
			bool ok = check(one.notes.size() == 1 && near(one.notes[0].start, 0.0) && !one.notes[0].tied && one.notes[0].length > 0.5, "held over the seam, it is the first note of the loop, struck there");
			ok &= check(sameNotes(fitted(one, to).notes, one.notes) && sameNotes(fitted(one, {}).notes, held.notes), "and comes back in its two halves");
			ok &= check(near(fitted(brief, to).notes[0].start, 0.0) && sameNotes(fitted(fitted(brief, to), {}).notes, brief.notes), "a brief one goes there as well");
			auto once = brief;
			once.loop = false;
			ok &= check(near(fitted(once, to).notes[0].start, 15.92), "without a loop there is nowhere to go");
			const auto drone = fitted(phraseOf({[&] { auto n = tail; n.length = 16.0; return n; }(), {15.92, 0.08, 60, 0.7f}}), to);
			ok &= check(drone.notes.size() == 1 && near(drone.notes[0].length, 16.0), "a whole turn stays a whole turn");
			return ok;
		}

		bool placed()
		{
			auto phrase = phraseOf({{0.04, 0.5, 60, 0.7f}, {1.07, 0.5, 62, 0.7f}});
			phrase.notes[1].settle(true);
			Quantize to;
			to.grid = 1.0;
			auto now = fitted(phrase, to);
			bool ok = check(near(now.notes[0].start, 0.0) && near(now.notes[1].start, 1.07), "a note a hand has placed stays there");
			Quantizer::hold(now, {now.notes[1]}, true);
			ok &= check(near(now.notes[1].start, 1.0) && !now.notes[1].placed, "until it is brought to the grid");
			Quantizer::hold(now, {now.notes[0]}, false);
			ok &= check(near(now.notes[0].start, 0.04) && now.notes[0].placed && near(now.notes[1].start, 1.0), "one note alone goes back to where it was played");

			auto pasted = now;
			PhraseEdit::paste(pasted, PhraseEdit::copy(now, PhraseEdit::everyLane(), 1.0, 2.0), 5.0);
			pasted.arrange();
			ok &= check(pasted.notes.back().placed && pasted.notes.back().drift == 0.0 && near(pasted.notes.back().start, 5.0), "a copy is put where it is pasted");
			return ok;
		}

		bool saved()
		{
			SequencerData written, read;
			auto phrase = phraseOf(hand());
			phrase.notes[3].settle(true);
			phrase = fitted(phrase, {0.5, true, 0.75f, 0.6f, true});
			phrase.notes[5].tied = true;
			written.phrases.set({0, 1}, phrase);
			read.fromXml(*written.toXml());
			const auto back = read.phrases.edit({0, 1});
			return check(back.quantize == phrase.quantize && sameNotes(back.notes, phrase.notes) && near(back.notes[2].drift, phrase.notes[2].drift), "a session keeps the grid, and what was played");
		}

		// Played ahead of the grid, a note is written once the playhead is beyond it: it was heard under the hand already.
		bool taken()
		{
			const auto touch = [](double position, float velocity, int note = 60) { return PhraseTouch{LfoNone, position, position, velocity, note, 0}; };
			auto phrase = phraseOf({});
			phrase.quantize.grid = 0.5;
			PhraseTake take;
			take.add(touch(0.9, 0.8f), phrase);
			take.add(touch(0.95, 0.0f), phrase);
			const bool early = take.waits() && !take.follow(1.02, phrase) && phrase.notes.empty();
			const bool after = take.follow(1.3, phrase) && !take.waits() && phrase.notes.size() == 1 && near(phrase.notes[0].start, 1.0) && near(phrase.notes[0].drift, -0.1);
			bool ok = check(early && after, "a note played early is written when its place has gone by");
			take.add(touch(15.9, 0.6f, 62), phrase);
			take.add(touch(15.95, 0.0f, 62), phrase);
			const bool turning = !take.follow(15.99, phrase) && !take.follow(0.1, phrase) && take.follow(0.4, phrase);
			ok &= check(turning && phrase.notes.size() == 2 && near(phrase.noteAt(0.01)->start, 0.0) && phrase.noteAt(0.01)->note == 62, "over the end of the loop as well");
			take.add(touch(4.1, 0.6f, 64), phrase);
			take.finish(phrase);
			ok &= check(phrase.notes.size() == 3 && near(phrase.notes[2].start, 4.0), "and all of them when the take ends");

			auto free = phraseOf({});
			PhraseTake plain;
			plain.add(touch(0.9, 0.8f), free);
			plain.add(touch(0.95, 0.0f), free);
			ok &= check(!plain.waits() && free.notes.size() == 1 && near(free.notes[0].start, 0.9), "without a grid it is written at once, as it was played");
			return ok;
		}

		// A key held while the loop turns goes on; the same two notes written apart are struck twice.
		bool heldOver()
		{
			const auto level = [](bool tied)
			{
				PhraseStage stage("Piano", true);
				auto phrase = phraseOf({{0.0, 1.0, 60, 0.7f}, {3.0, 1.0, 60, 0.7f}}, 4.0);
				phrase.notes[0].tied = tied;
				stage.data->phrases.set({0, 0}, phrase);
				const auto sound = stage.play(0.0, 5.0, 480);
				const auto energy = [&sound](double from, double to)
				{
					double sum = 0.0;
					for (auto i = static_cast<std::size_t>(from * PhraseStage::QUARTER_SAMPLES); i < static_cast<std::size_t>(to * PhraseStage::QUARTER_SAMPLES); ++i)
						sum += static_cast<double>(sound[i]) * sound[i];
					return sum / (to - from);
				};
				return 10.0 * std::log10(energy(4.0, 4.1) / energy(3.85, 3.99));
			};
			const double on = level(true), again = level(false);
			std::printf("    where the loop turns: %+.1f dB held, %+.1f dB struck again\n", on, again);
			return check(on < 0.5 && again > on + 2.0, "a key held over the seam is not struck again");
		}
	}

	bool QuantizeTest::run()
	{
		bool ok = grid();
		for (const auto part : {reversible, ends, early, placed, saved, taken, heldOver})
			ok &= part();
		return ok;
	}
}
