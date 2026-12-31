// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/AirForecastTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/BreathFinder.h"
#include "core/rolls/BreathMarks.h"
#include "core/rolls/PhraseEdit.h"
#include "core/winds/AirForecast.h"
#include "models/sequencer/SequencerData.h"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double QUARTER = PhraseStage::QUARTER_SAMPLES, SECONDS = 60.0 / PhraseStage::BPM, BAR = 4.0;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}
		PhraseStage::Change breathing(Breathing habit)
		{
			return [habit](Settings &settings)
			{
				settings.values[std::string(ParameterRegistry::modulePrefix(0)) + "breathing"] = static_cast<float>(habit);
				settings.values[std::string(ParameterRegistry::modulePrefix(0)) + "blow_vibrato"] = 0.0f;
			};
		}
		Phrase melody(double quarters, double each, int note, float velocity)
		{
			Phrase phrase;
			phrase.enabled = phrase.flute = true;
			phrase.length = phrase.loopEnd = quarters;
			for (double at = 0.0; at < quarters; at += each)
				phrase.notes.push_back({at, each * 0.96, note + 2 * (static_cast<int>(at / each) % 3), velocity});
			phrase.arrange();
			return phrase;
		}
		double level(const std::vector<float> &x, double from, double to) // dB, between two quarters
		{
			double energy = 0.0;
			const auto first = static_cast<std::size_t>(from * QUARTER), last = std::min(x.size(), static_cast<std::size_t>(to * QUARTER));
			for (auto i = first; i < last; ++i)
				energy += static_cast<double>(x[i]) * x[i];
			return 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-20);
		}

		// What the lungs of the engine hold while it plays, against the line that is drawn.
		bool asPlayed(const char *preset, Breathing habit, const Phrase &phrase, double quarters)
		{
			PhraseStage stage(preset, true, breathing(habit));
			stage.data->phrases.set({0, 0}, phrase);
			const auto written = stage.data->phrases.get({0, 0});
			const auto line = AirForecast(*written, stage.model->modules[0], BAR, SECONDS).read();
			double apart = 0.0, where = 0.0; // up to the first breath nobody wrote: how deep each of those is varies
			int gasps = 0;
			bool was = false;
			constexpr double STEP = 0.125;
			int foreseen = 0;
			for (const auto *all : {&line.gasps, &line.gaspsAgain})
				for (const auto &one : *all)
					foreseen += one.start + (all == &line.gasps ? 0.0 : written->loopEnd - written->loopStart) < quarters;
			for (double at = 0.0; at < quarters; at += STEP)
			{
				stage.play(at, STEP, RENDER_BLOCK_SIZE);
				const auto now = stage.engine->shown().breath(0);
				const bool second = at + STEP >= written->loopEnd;
				const float said = line.at(second ? at + STEP - written->loopEnd + written->loopStart : at + STEP, second);
				if (gasps == 0 && !now.inhaling && said >= 0.0f && std::abs(said - now.air) > apart)
				{
					apart = std::abs(said - now.air);
					where = at + STEP;
				}
				const bool held = written->noteAt(written->fold(at)) != nullptr && written->noteAt(written->fold(at + STEP)) != nullptr; // a breath snatched as the note dies away costs none of it
				gasps += now.inhaling && now.blowing && held && !was;
				was = now.inhaling && now.blowing && held;
			}
			std::printf("  %-12s %s: %.3f of the lungs apart at most, at %.2f; %d breaths caught, %d foreseen\n", preset, habit == RunsOut ? "runs out" : "circular", apart, where, gasps, foreseen);
			return apart < 0.02 && (habit != RunsOut || std::abs(gasps - foreseen) <= 1);
		}

		bool foresees()
		{
			bool ok = true;
			auto rests = melody(24.0, 3.0, 67, 0.8f);
			rests.breaths = {{5.5, 0.5}, {11.0, 1.0}, {17.2, 0.8}};
			ok &= asPlayed("Bansuri", RunsOut, rests, 40.0);
			ok &= asPlayed("Concert Flute", RunsOut, melody(32.0, 8.0, 72, 0.9f), 32.0);
			auto pushed = melody(32.0, 4.0, 67, 0.6f);
			pushed.curve(BREATH_LANE) = {{0.0, 0.5f}, {8.0, 0.9f}, {16.0, 0.3f}, {24.0, 0.5f}};
			pushed.curve(LIPS_LANE) = {{0.0, 0.5f}, {20.0, 0.9f}};
			ok &= asPlayed("Bansuri", RunsOut, pushed, 32.0);
			ok &= asPlayed("Fujara", RunsOut, melody(16.0, 4.0, 55, 0.8f), 16.0);
			ok &= asPlayed("Clarinet", RunsOut, melody(64.0, 16.0, 60, 0.9f), 64.0);
			ok &= asPlayed("Bansuri", CircularBreath, melody(32.0, 8.0, 67, 0.8f), 32.0);
			return check(ok, "the line is what the lungs of the engine do");
		}

		// The note stops there, the player breathes, and it begins again; the loop does it every time.
		bool cuts()
		{
			auto phrase = melody(8.0, 8.0, 67, 0.7f);
			phrase.breaths = {{3.0, 1.0}};
			bool ok = true;
			for (const bool chords : {false, true})
			{
				phrase.chords = chords;
				PhraseStage stage("Bansuri", true, breathing(RunsOut));
				stage.data->phrases.set({0, 0}, phrase);
				stage.play(0.0, 16.0, RENDER_BLOCK_SIZE);
				const auto &x = stage.stem;
				std::printf("  %.1f dB, %.1f in the breath, %.1f after it; %.1f the second time\n", level(x, 2.0, 3.0), level(x, 3.6, 3.95), level(x, 4.5, 5.5), level(x, 11.6, 11.95));
				ok &= level(x, 3.6, 3.95) < level(x, 2.0, 3.0) - 30.0 && level(x, 4.5, 5.5) > level(x, 2.0, 3.0) - 3.0 && level(x, 11.6, 11.95) < level(x, 2.0, 3.0) - 30.0;
			}
			ok = check(ok, "a breath cuts the note, which begins again after it, at each turn");
			PhraseStage whole("Bansuri", true, breathing(RunsOut)), small("Bansuri", true, breathing(RunsOut));
			whole.data->phrases.set({0, 0}, phrase);
			small.data->phrases.set({0, 0}, phrase);
			whole.play(0.0, 6.0, 480);
			small.play(0.0, 6.0, 64);
			double apart = 0.0;
			for (std::size_t i = 0; i < whole.stem.size(); ++i)
				apart = std::max(apart, std::abs(static_cast<double>(whole.stem[i]) - small.stem[i]));
			ok &= check(apart < 1e-4, "the size of the blocks changes nothing");

			auto bare = phrase;
			bare.breaths.clear();
			PhraseStage with("Sarod", true), without("Sarod", true);
			with.data->phrases.set({0, 0}, phrase);
			without.data->phrases.set({0, 0}, bare);
			return ok & check(with.play(0.0, 6.0, RENDER_BLOCK_SIZE) == without.play(0.0, 6.0, RENDER_BLOCK_SIZE), "a string does not breathe");
		}

		bool finds()
		{
			PhraseStage stage("Bansuri", true, breathing(RunsOut));
			const auto &sound = stage.model->modules[0];
			bool ok = true;
			for (const auto &[quarters, each, loud] : {std::tuple{64.0, 1.0, 0.9f}, {64.0, 6.0, 0.9f}, {48.0, 48.0, 0.7f}, {16.0, 2.0, 1.0f}})
			{
				auto phrase = melody(quarters, each, 67, loud);
				const bool lacked = std::isfinite(AirForecast(phrase, sound, BAR, SECONDS).firstGasp());
				const int count = BreathFinder::place(phrase, sound, BAR, SECONDS);
				int atEnds = 0;
				for (const auto &one : phrase.breaths)
					atEnds += std::any_of(phrase.notes.begin(), phrase.notes.end(), [&](const auto &n) { return one.start > n.start && one.start < n.end() && one.end() >= n.end() - 1e-6; }) ? 1 : 0;
				std::printf("  notes of %4.0f over %2.0f: %d breaths, %d at the end of a note\n", each, quarters, count, atEnds);
				ok &= lacked == (count > 0) && !std::isfinite(AirForecast(phrase, sound, BAR, SECONDS).firstGasp()) && (each > 8.0 || atEnds == count);
				const auto kept = phrase.breaths;
				ok &= BreathFinder::place(phrase, sound, BAR, SECONDS) == 0 && phrase.breaths == kept;
			}
			auto longest = melody(1200.0, 1.0, 67, 0.9f);
			longest.breaths.clear();
			auto from = std::chrono::steady_clock::now();
			AirForecast(longest, sound, BAR, SECONDS).read();
			const double once = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
			from = std::chrono::steady_clock::now();
			const int all = BreathFinder::place(longest, sound, BAR, SECONDS);
			std::printf("  ten minutes: foreseen in %.0f ms, %d breaths found in %.0f ms\n", once, all, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count());
			return check(ok, "the breaths that are missing are written at the end of notes, and the air is enough then");
		}

		bool keeps()
		{
			auto data = std::make_unique<SequencerData>(), back = std::make_unique<SequencerData>();
			auto phrase = melody(16.0, 4.0, 67, 0.7f);
			phrase.breaths = {{3.5, 0.5}, {7.0, 1.0}, {15.0, 0.5}};
			phrase.locked[AIR_LANE] = true;
			data->phrases.set({0, 1}, phrase);
			back->fromXml(*data->toXml());
			const auto read = back->phrases.edit({0, 1});
			bool ok = check(read == data->phrases.edit({0, 1}) && read.breaths == phrase.breaths && read.locked[AIR_LANE], "saved and opened again");
			auto cut = phrase;
			PhraseEdit::resize(cut, 8.0);
			const bool shorter = cut.breaths.size() == 2;
			PhraseEdit::resize(cut, 16.0);
			ok &= check(shorter && cut.breaths == phrase.breaths, "a shorter roll gives them back when it is lengthened");
			auto pasted = phrase;
			PhraseEdit::paste(pasted, PhraseEdit::copy(phrase, PhraseEdit::lane(AIR_LANE), 3.0, 7.5), 8.0);
			ok &= check(pasted.notes == phrase.notes && pasted.breaths == BreathMarks::List{{3.5, 0.5}, {7.0, 1.0}, {8.5, 0.5}, {12.0, 0.5}, {15.0, 0.5}}, "copied and pasted alone, cut where the piece ends");
			PhraseEdit::erase(pasted, PhraseEdit::lane(AIR_LANE), 3.0, 8.2);
			ok &= check(pasted.breaths.size() == 3, "taken away in a selection");
			BreathMarks::List two{{4.0, 1.0}, {1.0, 0.5}, {4.5, 2.0}, {9.0, 0.0}, {-1.0, 1.5}};
			BreathMarks::arrange(two);
			ok &= check(two == BreathMarks::List{{0.0, 0.5}, {1.0, 0.5}, {4.0, 2.5}}, "two that touch are one");
			return ok;
		}
	}

	bool AirForecastTest::run()
	{
		bool ok = cuts();
		ok &= foresees();
		ok &= finds();
		return keeps() && ok;
	}
}
