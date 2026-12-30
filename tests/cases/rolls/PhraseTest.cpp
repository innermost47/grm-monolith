// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/rolls/PhraseTest.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <thread>
#include "core/engine/Engine.h"
#include "core/gestures/GestureTargets.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/scenes/SceneBank.h"
#include "core/gestures/GestureShapes.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhrasePlayer.h"
#include "core/rolls/PhraseRecorder.h"
#include "core/rolls/PhraseTake.h"
#include "core/sequencer/SequencerPlayer.h"
#include "models/bodies/ModuleGeom.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/measure/BandEnergy.h"
#include "support/stage/PhraseStage.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Stage = PhraseStage;
		constexpr double BPM = PhraseStage::BPM, QUARTER_SAMPLES = PhraseStage::QUARTER_SAMPLES;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		double rmsDb(const std::vector<float> &x, double fromQuarter, double toQuarter)
		{
			double energy = 0.0;
			const auto first = static_cast<size_t>(fromQuarter * QUARTER_SAMPLES), last = static_cast<size_t>(toQuarter * QUARTER_SAMPLES);
			for (size_t i = first; i < last; ++i)
				energy += static_cast<double>(x[i]) * x[i];
			return 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-30);
		}

		Phrase drone(double length)
		{
			Phrase phrase;
			phrase.enabled = true;
			phrase.length = phrase.loopEnd = length;
			phrase.notes.push_back({0.0, length, 36, 0.8f});
			return phrase;
		}

		bool geometry()
		{
			Phrase p;
			p.length = 32.0;
			p.loopStart = 8.0;
			p.loopEnd = 16.0;
			p.notes = {{4.0, 2.0, 50, 0.8f}, {0.0, 6.0, 48, 0.8f}, {40.0, 1.0, 60, 0.8f}, {20.0, 1.0, 55, 0.8f}};
			p.curve(LfoVowel) = {{8.0, 1.0f}, {0.0, 0.0f}, {std::nan(""), 0.5f}};
			p.arrange();
			bool ok = check(p.notes.size() == 3 && p.notes[0].note == 48 && p.curve(LfoVowel).size() == 2, "sorted, what stands outside the phrase left out");
			ok &= check(p.noteAt(5.0)->note == 50 && p.noteAt(1.0)->note == 48 && p.noteAt(6.0) == nullptr && p.nextChange(1.0) == 4.0 &&
							p.nextChange(4.5) == 6.0 && p.nextChange(12.0) == 16.0,
						"the last note started sounds, and the next change is found");
			ok &= check(p.fold(15.0) == 15.0 && p.fold(16.0) == 8.0 && p.fold(1000003.0) == 11.0, "a partial loop, one million quarters later too");
			p.loop = false;
			ok &= check(p.fold(31.0) == 31.0 && p.fold(33.0) < 0.0, "without a loop the phrase ends");
			ok &= check(std::abs(Phrase::valueAt(p.curve(LfoVowel), 4.0, false) - 0.5f) < 1e-6f && Phrase::valueAt(p.curve(LfoVowel), 4.0, true) == 0.0f,
						"curves are continuous, switches hold");
			p.curve(LfoVowel)[0].bend = 1.0f;
			ok &= check(Phrase::valueAt(p.curve(LfoVowel), 4.0, false) > 0.9f && Phrase::valueAt(p.curve(LfoVowel), 7.9999, false) > 0.999f, "a bent segment keeps its ends");
			bool roundTrip = true;
			for (int t = LfoNone + 1; t < LfoRateBase; ++t)
				for (float v : {0.0f, 0.25f, 0.7f, 1.0f})
					roundTrip &= std::abs(GestureTargets::travel(t, GestureTargets::value(t, v)) - v) < 1e-3f;
			return check(roundTrip, "every knob's travel and value convert both ways") && ok;
		}

		bool playing()
		{
			bool ok = true;
			Phrase phrase = drone(8.0);
			phrase.notes = {{0.5, 1.0, 36, 0.8f}, {2.0, 2.0, 36, 0.8f}, {3.5, 2.0, 43, 0.8f}};
			phrase.curve(LfoVowel) = {{0.0, 0.1f}, {4.0, 0.9f}, {8.0, 0.1f}};
			std::vector<std::vector<float>> takes;
			for (int block : {64, 480, 1777})
			{
				Stage stage("Didgeridoo");
				stage.data->phrases.set({0, 0}, phrase);
				takes.push_back(stage.play(0.0, 8.0, block, block == 480));
				if (block == 480)
					ok &= check(stage.allocations == 0, "playing a phrase allocates nothing");
			}
			float apart = 0.0f;
			for (size_t i = 0; i < takes[0].size(); ++i)
				apart = std::max({apart, std::abs(takes[0][i] - takes[1][i]), std::abs(takes[0][i] - takes[2][i])});
			std::printf("    largest difference between block sizes %.1e\n", apart);
			ok &= check(apart < 1e-4f, "the same notes and curves at 64, 480 and 1777 samples a block");
			ok &= check(rmsDb(takes[0], 0.0, 0.49) < -200.0 && rmsDb(takes[0], 0.8, 1.4) > -40.0 && rmsDb(takes[0], 7.0, 8.0) < rmsDb(takes[0], 4.0, 5.0) - 20.0,
						"notes start and stop where they are written");

			Stage stage("Didgeridoo");
			phrase.curve(LfoVowel) = {{0.0, 0.9f}};
			stage.data->phrases.set({0, 0}, phrase);
			const auto still = stage.play(0.0, 8.0, 480);
			float moved = 0.0f;
			for (size_t i = 0; i < still.size(); ++i)
				moved = std::max(moved, std::abs(still[i] - takes[1][i]));
			return check(moved > 0.01f, "the curve is heard") && ok;
		}

		// The breath never stops at the loop's seam, however many times it turns; a seek lands in the held note.
		bool droneAndSeek()
		{
			Stage stage("Didgeridoo");
			stage.data->phrases.set({0, 0}, drone(4.0));
			const auto out = stage.play(0.0, 24.0, 512);
			double quietest = 0.0;
			for (double q = 2.0; q < 24.0; q += 0.05)
				quietest = std::min(quietest, rmsDb(out, q, q + 0.05) - rmsDb(out, 2.0, 24.0));
			std::printf("    drone over six loops, quietest 25 ms %.1f dB\n", quietest);
			bool ok = check(quietest > -9.0, "a drone goes through its loop without a new attack");

			Stage late("Didgeridoo");
			late.data->phrases.set({0, 0}, drone(400.0));
			ok &= check(rmsDb(late.play(333.25, 2.0, 512), 1.0, 2.0) > -40.0, "a transport started in bar 84 finds the held note");

			Stage off("Didgeridoo");
			auto muted = drone(4.0);
			muted.enabled = false;
			off.data->phrases.set({0, 0}, muted);
			return check(rmsDb(off.play(0.0, 2.0, 512), 0.0, 2.0) < -200.0, "a phrase turned off leaves the track to its steps") && ok;
		}

		bool session()
		{
			auto data = std::make_unique<SequencerData>();
			auto phrase = drone(100.0);
			phrase.loop = false;
			phrase.loopStart = 12.0;
			phrase.loopEnd = 20.0;
			phrase.curve(LfoMouth) = {{0.0, 0.25f, 0.5f}, {33.333333, 1.0f}};
			phrase.curve(LfoToot) = {{8.0, 1.0f}, {9.0, 0.0f}};
			phrase.locked[NOTE_LANE] = phrase.locked[LfoToot] = true;
			data->phrases.set({5, 2}, phrase);
			phrase.arrange();
			auto back = std::make_unique<SequencerData>();
			back->fromXml(*data->toXml());
			bool ok = check(back->phrases.get({5, 2}) && *back->phrases.get({5, 2}) == phrase && !back->phrases.get({5, 1}), "a session keeps the phrases, and what is locked in them");
			auto pulled = phrase;
			pulled.notes.clear();
			pulled.curve(LfoToot).clear();
			pulled.curve(LfoMouth).clear();
			PhraseEdit::keepLocked(phrase, pulled);
			ok &= check(pulled.notes == phrase.notes && pulled.curve(LfoToot) == phrase.curve(LfoToot) && pulled.curve(LfoMouth).empty(), "a locked lane is given back, the others go");
			phrase.notes.push_back({40.0, 12.0, 60, 0.6f, 0.125, -0.25, true});
			phrase.arrange();
			auto shortRoll = phrase;
			PhraseEdit::resize(shortRoll, 48.0);
			PhraseEdit::resize(shortRoll, 8.0);
			ok &= check(shortRoll.notes.size() == 1 && shortRoll.notes.front().end() == 8.0 && shortRoll.curve(LfoMouth).size() == 1,
						"only the active notes and points play");
			auto duplicated = shortRoll;
			PhraseEdit::resize(duplicated, phrase.length);
			duplicated.notes.clear();
			duplicated.curve(LfoToot).clear();
			PhraseEdit::keepLocked(shortRoll, duplicated);
			ok &= check(duplicated == phrase, "locked lanes return even when an edit extends the roll");
			shortRoll.notes.front().velocity = phrase.notes.front().velocity = 0.5f;
			data->phrases.set({5, 2}, shortRoll);
			back->fromXml(*juce::parseXML(data->toXml()->toString()));
			auto restored = back->phrases.edit({5, 2});
			PhraseEdit::resize(restored, 44.0);
			ok &= check(restored.notes.size() == 2 && restored.notes.back().end() == 44.0 && restored.curves == phrase.curves,
						"a partial extension after reopening restores curves and clips held notes at the new edge");
			PhraseEdit::resize(restored, phrase.length);
			ok &= check(restored == phrase, "the whole phrase returns with timing, locked lanes and edits to the visible bars");
			const auto copied = SceneBank::copy(*back, 5);
			SceneBank::paste(*back, 9, copied);
			ok &= check(back->phrases.enabled({9, 2}) && back->isEdited(9), "copying a scene copies its phrases");
			back->resetScene(9);
			return check(!back->phrases.get({9, 2}) && !back->isEdited(9), "resetting a scene forgets them") && ok;
		}

		// A writer replaces the phrase while a reader walks it: every value read belongs to a single phrase.
		bool exchange()
		{
			PhraseBank bank;
			std::atomic<bool> done{false}, torn{false};
			const auto uniform = [](float v)
			{
				Phrase p;
				p.enabled = true;
				for (int i = 0; i < 200; ++i)
					p.curve(LfoVowel).push_back({i * 0.05, v});
				return p;
			};
			bank.set({0, 0}, uniform(0.0f));
			std::thread reader([&]
							   {
				while (!done.load())
				{
					const auto *p = bank.acquire({0, 0});
					for (const auto &point : p->curve(LfoVowel))
						if (point.value != p->curve(LfoVowel)[0].value)
							torn.store(true);
				} });
			for (int i = 0; i < 4000; ++i)
				bank.set({0, 0}, uniform(static_cast<float>(i % 7) / 7.0f));
			done.store(true);
			reader.join();
			return check(!torn.load(), "a phrase edited while it plays is read whole");
		}
	}

	namespace
	{
		bool sameOutside(const Phrase &a, const Phrase &b, int target, double from, double to)
		{
			bool same = true;
			for (double t = 0.0; t <= a.length; t += 0.0137)
				if (t < from || t > to)
					same &= std::abs(Phrase::valueAt(a.curve(target), t, false) - Phrase::valueAt(b.curve(target), t, false)) < 0.02f;
			return same;
		}

		bool shapes()
		{
			Phrase p;
			p.curve(LfoVowel) = {{0.0, 0.2f, 0.7f}, {7.0, 0.9f, -0.6f}, {16.0, 0.3f}};
			const auto before = p;
			std::size_t points = 0;
			bool outside = true, bounded = true;
			for (const auto *list : {&GestureShapes::common(), &GestureShapes::of(LfoForce), &GestureShapes::of(LfoVowel), &GestureShapes::of(LfoCall), &GestureShapes::of(LfoCallPitch)})
				for (const auto &shape : *list)
				{
					p = before;
					GestureShapes::write(p, LfoVowel, shape, 4.5, 11.25, 4.0, 0.0f, 1.0f);
					outside &= sameOutside(p, before, LfoVowel, 4.5, 11.25);
					points = std::max(points, p.curve(LfoVowel).size());
					for (const auto &q : p.curve(LfoVowel))
						bounded &= q.value >= 0.0f && q.value <= 1.0f;
				}
			std::printf("    longest shape: %zu points over seven beats\n", points);
			bool ok = check(outside && bounded && points < 320, "a shape in a selection leaves the rest as it was");
			p = before;
			GestureShapes::write(p, LfoNose, GestureShapes::of(LfoNose)[0], 0.0, 16.0, 4.0, 0.0f, 1.0f);
			int breaths = 0;
			for (const auto &q : p.curve(LfoNose))
				breaths += q.value == 1.0f;
			ok &= check(breaths == 4 && Phrase::valueAt(p.curve(LfoNose), 3.7, true) == 1.0f && Phrase::valueAt(p.curve(LfoNose), 4.1, true) == 0.0f, "a breath before each bar");

			p = before;
			const auto clip = PhraseEdit::copy(p, PhraseEdit::everyLane(), 3.0, 9.0);
			PhraseEdit::paste(p, clip, 10.0);
			bool copied = true;
			for (double t = 0.01; t < 5.99; t += 0.1)
				copied &= std::abs(Phrase::valueAt(p.curve(LfoVowel), 10.0 + t, false) - Phrase::valueAt(before.curve(LfoVowel), 3.0 + t, false)) < 0.02f;
			return check(copied && sameOutside(p, before, LfoVowel, 10.0, 16.0), "a copied stretch keeps its bends and stays in its place") && ok;
		}

		// A 7-bit controller sweeps slowly, rests, then jumps, while a key is played over the loop's seam.
		bool recording()
		{
			std::array<std::atomic<float>, LfoRateBase> knobs{};
			PhraseRecorder::Knobs watched{};
			for (int t = LfoNone + 1; t < LfoRateBase; ++t)
				watched[0][static_cast<std::size_t>(t)] = &knobs[static_cast<std::size_t>(t)];
			PhraseRecorder recorder(watched);
			PhraseTake take;
			Phrase phrase = drone(8.0);
			phrase.locked[LfoMouth] = true;
			phrase.curve(LfoVowel) = {{0.0, 0.5f}, {8.0, 0.5f}};
			phrase.curve(LfoMouth) = {{0.0, 0.1f}, {8.0, 0.9f}};
			const auto before = phrase;
			auto &knob = knobs[LfoVowel];
			knob.store(GestureTargets::value(LfoVowel, 0.0f));
			recorder.arm(true);
			recorder.listenTo(1u);
			PhraseTouch touch;
			const auto sweep = [](double q) { return q < 3.0 ? (q - 1.0) / 2.0 : q < 4.0 ? 1.0 : 0.2; };
			for (double song = 0.0; song < 10.0; song += 0.01)
			{
				if (song >= 1.0 && song < 4.3)
					knob.store(GestureTargets::value(LfoVowel, static_cast<float>(std::round(sweep(song) * 127.0) / 127.0)));
				knobs[LfoMouth].store(GestureTargets::value(LfoMouth, static_cast<float>(song / 10.0)));
				recorder.watch(0, phrase.fold(song), song);
				if (std::abs(song - 6.0) < 1e-6)
					recorder.key(40, 0.9f);
				if (std::abs(song - 9.0) < 1e-6)
					recorder.key(40, 0.0f);
				while (recorder.pull(touch))
					take.add(touch, phrase);
				phrase.arrange();
			}
			take.finish(phrase);
			float worst = 0.0f, stair = 0.0f;
			for (double q = 1.05; q < 2.95; q += 0.01)
			{
				worst = std::max(worst, std::abs(Phrase::valueAt(phrase.curve(LfoVowel), q, false) - static_cast<float>(sweep(q))));
				stair = std::max(stair, std::abs(Phrase::valueAt(phrase.curve(LfoVowel), q + 0.002, false) - Phrase::valueAt(phrase.curve(LfoVowel), q, false)));
			}
			std::printf("    slow sweep: %zu points, largest error %.4f, largest jump in 1 ms %.4f\n", phrase.curve(LfoVowel).size(), worst, stair);
			bool ok = check(worst < 0.02f && stair < 0.004f && phrase.curve(LfoVowel).size() < 24, "a 7-bit controller is written as slopes, not stairs");
			ok &= check(Phrase::valueAt(phrase.curve(LfoVowel), 3.6, false) > 0.97f && std::abs(Phrase::valueAt(phrase.curve(LfoVowel), 4.05, false) - 0.2f) < 0.03f, "a jump after a rest stays a jump");
			ok &= check(sameOutside(phrase, before, LfoVowel, 0.98, 6.32) && phrase.curve(LfoMouth) == before.curve(LfoMouth), "what was not touched is kept, and what is locked, however its knob turns");
			const auto played = std::count_if(phrase.notes.begin(), phrase.notes.end(), [](const auto &n) { return n.note == 40; });
			ok &= check(played == 2 && std::abs(phrase.noteAt(0.5)->end() - 1.0) < 0.02 && std::abs(phrase.noteAt(7.0)->start - 6.0) < 0.02 && phrase.noteAt(3.0) == nullptr,
						"a key held across the loop is written on both sides");
			return ok;
		}

		// A knob that the mouse holds still is heard in place of its curve, and written for as long as it is held.
		bool hand()
		{
			std::array<std::atomic<float>, LfoRateBase> knobs{};
			PhraseRecorder::Knobs watched{};
			for (int t = LfoNone + 1; t < LfoRateBase; ++t)
				watched[2][static_cast<std::size_t>(t)] = &knobs[static_cast<std::size_t>(t)];
			PhraseRecorder recorder(watched);
			const auto run = [&](double from, double to)
			{
				for (double song = from; song < to; song += 0.01)
					recorder.watch(2, song, song);
			};
			run(0.0, 1.0);
			bool ok = check(!recorder.touched(2, LfoJaw), "a knob nobody touches follows its curve");
			recorder.hold(2, LfoJaw, true);
			run(1.0, 9.0);
			ok &= check(recorder.touched(2, LfoJaw) && !recorder.touched(2, LfoTongue) && !recorder.touched(1, LfoJaw), "a held one is in the hand, without recording");
			PhraseTouch touch;
			ok &= check(!recorder.pull(touch), "and nothing is written");
			recorder.arm(true);
			run(9.0, 12.0);
			recorder.hold(2, LfoJaw, false);
			run(12.0, 16.0);
			PhraseTake take;
			Phrase phrase;
			phrase.automates = true;
			while (recorder.pull(touch))
				take.add(touch, phrase);
			take.finish(phrase);
			const auto &curve = phrase.curve(LfoJaw);
			ok &= check(!recorder.touched(2, LfoJaw) && !curve.empty() && curve.front().time < 9.2 && curve.back().time > 11.8 && curve.back().time < 14.1, "a take writes it while it is held");

			// The instrument of another pattern comes into the knobs while a take is on (KnobsHold).
			std::uint32_t writes = 0;
			const auto roll = [&](double from, double to)
			{
				for (double song = from; song < to; song += 0.01)
					recorder.watch(2, song, song, writes);
			};
			roll(16.0, 20.0);
			writes = 1;
			knobs[LfoTongue].store(0.4f);
			roll(20.0, 20.02);
			knobs[LfoTongue].store(0.8f);
			writes = 2;
			roll(20.02, 21.0);
			ok &= check(!recorder.touched(2, LfoTongue) && !recorder.pull(touch), "a sound that comes into the knobs is no hand on them");
			knobs[LfoTongue].store(0.5f);
			roll(21.0, 21.2);
			ok &= check(recorder.touched(2, LfoTongue) && recorder.pull(touch) && touch.target == LfoTongue, "the next turn of a knob is");
			return ok;
		}

		// Curves over the steps, and the notes from the steps to the phrase and back.
		bool steps()
		{
			Stage stage("Didgeridoo");
			Phrase curves;
			curves.automates = true;
			curves.curve(LfoTongue) = {{0.0, 0.2f}, {4.0, 0.8f}};
			stage.data->phrases.set({0, 0}, curves);
			const auto sound = stage.play(0.0, 2.0, RENDER_BLOCK_SIZE);
			GestureFrame frame;
			stage.player.gestures(0, 2.0, frame);
			bool ok = check(rmsDb(sound, 0.0, 2.0) < -200.0 && !stage.data->phrases.enabled({0, 0}) && frame.moved[LfoTongue] && std::abs(frame.travel[LfoTongue] - 0.5f) < 0.01f,
							"curves play over the steps, without a note of their own");

			const SequencerGrid grid{SequencerGrid::signature(4, 4), false};
			auto data = std::make_unique<SequencerData>();
			auto &track = data->steps(0);
			const auto put = [&track](std::size_t i, int note, bool hold, bool slide)
			{
				track[i].gate.store(true);
				track[i].note.store(note);
				track[i].hold.store(hold);
				track[i].slide.store(slide);
			};
			put(0, 40, false, true);
			put(1, 43, false, false);
			put(4, 45, true, false);
			put(12, 47, false, false);
			auto phrase = PhraseEdit::fromSteps(track, grid);
			ok &= check(PhraseEdit::tells(track, phrase, grid), "steps written as notes are read back the same");
			phrase.notes[3].note = 50;
			phrase.notes.push_back({2.0, 0.25, 52, 0.6f});
			phrase.arrange();
			ok &= check(!PhraseEdit::tells(track, phrase, grid), "a moved note is seen");
			track[12].hardness.store(0.3f);
			PhraseEdit::toSteps(phrase, track, grid);
			ok &= check(PhraseEdit::tells(track, phrase, grid) && track[12].note.load() == 50 && track[12].hardness.load() == 0.3f && track[8].gate.load() && track[8].note.load() == 52 &&
							track[4].hold.load() && track[0].slide.load() && !track[2].gate.load(),
						"the notes go back to the steps, which keep the rest of what they hold");
			return ok;
		}
	}

	namespace
	{
		constexpr int MELODY = 62, CHIKARI = 40, LOW = 30; // a D of the main string, the string of Sa, a key under them all
		constexpr double MELODY_LOW = 285.0, MELODY_HIGH = 302.0, UNDER = 200.0; // Hz

		std::vector<float> both(const std::vector<float> &left)
		{
			std::vector<float> stereo;
			for (const float x : left)
				stereo.insert(stereo.end(), {x, x});
			return stereo;
		}

		double apart(const std::vector<float> &a, const std::vector<float> &b, double from, double to)
		{
			std::vector<float> difference(a.size());
			for (std::size_t i = 0; i < a.size(); ++i)
				difference[i] = a[i] - b[i];
			return rmsDb(difference, from, to);
		}

		bool besideTheMelody(const std::vector<float> &alone, const std::vector<float> &struck, double at, double end, const char *who)
		{
			const auto hz = [&](const std::vector<float> &x, double low, double high)
			{ return BandEnergy::spectrumDb(both(x), DEFAULT_SAMPLE_RATE, (end - 1.0) * SECONDS_PER_MINUTE / BPM, 0.45, low, high); };
			const double heard = apart(alone, struck, at, at + 0.4), melody = hz(struck, MELODY_LOW, MELODY_HIGH) - hz(alone, MELODY_LOW, MELODY_HIGH);
			const double low = hz(struck, 30.0, UNDER) - hz(struck, UNDER, 8000.0);
			std::printf("    %s: the open string %.1f dB, the melody %+.2f dB, under it %.1f dB\n", who, heard, melody, low);
			return check(apart(alone, struck, 0.0, at) < -200.0 && heard > -60.0 && std::abs(melody) < 1.5 && low < -20.0, "a rhythm key strikes its open string, and the melody goes on");
		}

		// A singer breathes in time when nobody has written the rests, and in the rests when the sentence is written.
		bool sentence()
		{
			Stage stage("Mongolian Throat", true);
			constexpr double LENGTH = 24.0, REST = 1.0, LOOP = 16.0; // quarters: twelve seconds, half of one
			const auto quietest = [&](std::vector<PhraseNote> notes, double from, double to, double loop = 0.0)
			{
				Phrase phrase;
				phrase.enabled = true;
				phrase.loop = loop > 0.0;
				phrase.length = phrase.loopEnd = loop > 0.0 ? loop : 2.0 * (LENGTH + REST);
				phrase.notes = std::move(notes);
				stage.data->phrases.set({0, 0}, std::move(phrase));
				stage.engine->reset();
				stage.player.stop(*stage.engine);
				const auto sound = stage.play(0.0, to, 512);
				double least = 0.0;
				for (double at = from; at < to - 0.25; at += 0.1)
					least = std::min(least, rmsDb(sound, at, at + 0.2));
				return least - rmsDb(sound, from, to);
			};
			const double held = quietest({{0.0, LENGTH, 48, 0.8f}}, 1.0, LENGTH - 0.2);
			const double cut = quietest({{0.0, LENGTH / 2.0, 48, 0.8f}, {LENGTH / 2.0, LENGTH / 2.0, 48, 0.8f}}, 1.0, LENGTH - 0.2);
			const double again = quietest({{0.0, LENGTH, 48, 0.8f}, {LENGTH + REST, LENGTH, 48, 0.8f}}, LENGTH + REST + 1.0, 2.0 * LENGTH);
			const double endless = quietest({{0.0, LOOP, 48, 0.8f}}, 1.0, 2.0 * LOOP, LOOP);
			std::printf("    a throat, quietest 100 ms with the room: %.1f dB in a sentence, %.1f dB in two notes that touch, %.1f dB in the next one, %.1f dB when it never ends\n", held, cut, again, endless);
			return check(held > -8.0 && cut > -12.0 && again > -8.0, "a sentence is sung in one breath, and the next after the rest that was written") &&
				   check(endless < held - 5.0, "a drone that never ends is breathed in time");
		}

		// The keys that strike the open strings of a sitar do so from its track too, beside the melody.
		bool openStrings()
		{
			Stage stage("Sitar and Tabla", true);
			const auto play = [&stage](Phrase::Notes notes)
			{
				Phrase phrase;
				phrase.enabled = true;
				phrase.length = phrase.loopEnd = 8.0;
				phrase.notes = std::move(notes);
				stage.data->phrases.set({0, 0}, std::move(phrase));
				stage.engine->reset();
				stage.player.stop(*stage.engine);
				return stage.play(0.0, 4.0, 512);
			};
			const auto alone = play({{0.0, 4.0, MELODY, 0.8f}});
			bool ok = besideTheMelody(alone, play({{0.0, 4.0, MELODY, 0.8f}, {1.0, 0.25, CHIKARI, 0.8f}, {2.0, 0.25, CHIKARI + 1, 0.8f}}), 1.0, 4.0, "a phrase");
			ok &= check(rmsDb(play({{0.0, 4.0, LOW, 0.8f}}), 0.0, 4.0) < -200.0, "a key under the melody that strikes nothing is silent, as on the keyboard");
			stage.data->phrases.set({0, 0}, Phrase{});

			// The same with steps: the held note crosses the stroke.
			auto &steps = stage.data->steps(0);
			steps[0].gate.store(true);
			steps[0].note.store(MELODY);
			steps[0].hold.store(true);
			const auto pace = [&]
			{
				PatternCue cue(*stage.data);
				SequencerPlayer player(cue);
				stage.engine->reset();
				stage.player.stop(*stage.engine);
				std::vector<float> sound;
				for (int step = 0; step < 16; ++step)
				{
					player.playStep(*stage.data, *stage.engine, {0, step, step * SEQ_STEP_IN_QUARTERS}, false);
					const auto more = stage.play(100.0 + 0.25 * step, 0.25, 480);
					sound.insert(sound.end(), more.begin(), more.end());
				}
				return sound;
			};
			const auto held = pace();
			steps[4].gate.store(true);
			steps[4].note.store(CHIKARI);
			return besideTheMelody(held, pace(), 1.0, 4.0, "steps") && ok;
		}
	}

	bool PhraseTest::run()
	{
		bool ok = geometry();
		ok &= playing();
		ok &= droneAndSeek();
		ok &= session();
		ok &= shapes();
		ok &= recording();
		ok &= hand();
		ok &= steps();
		ok &= openStrings();
		ok &= sentence();
		return exchange() && ok;
	}
}
