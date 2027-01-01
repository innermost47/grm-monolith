// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/BolTest.h"
#include <cstdio>
#include <memory>
#include <string>
#include "core/rolls/sung/SongText.h"
#include "core/rolls/tongue/SongDicer.h"
#include "models/sequencer/SequencerData.h"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		Phrase tune(const SequencerGrid &grid, double each)
		{
			Phrase phrase;
			phrase.enabled = phrase.voice = true;
			phrase.length = phrase.loopEnd = 2.0 * grid.barQuarters();
			for (double at = 0.0; at < phrase.length - 1e-6; at += each)
				phrase.notes.push_back({at, each, 60, 0.8f});
			phrase.arrange();
			phrase.dice.bols = true;
			return phrase;
		}
	}

	bool BolTest::run()
	{
		bool ok = true;
		const SongDicer::Time time{};
		const auto &grid = time.grid;
		int silent = 0, held = 0, waiting = 0, same = 0;
		for (unsigned seed = 0; seed < 40; ++seed)
			for (const double each : {1.0, 0.5, 0.25})
			{
				auto phrase = tune(grid, each), again = phrase;
				SongDicer::roll(phrase, time, seed);
				SongDicer::roll(again, time, seed);
				same += phrase == again;
				waiting += static_cast<int>(phrase.waiting.size());
				for (const auto &note : phrase.notes)
				{
					silent += note.word.none() || note.word.sounds.vowels[0].which < 0;
					held += note.word.holds;
				}
			}
		ok &= check(silent == 0 && held == 0 && waiting == 0, "each note has a stroke of its own, slow or quick: " + std::to_string(silent) + " silent, " + std::to_string(held) + " held, " + std::to_string(waiting) + " too many");
		ok &= check(same == 120, "one throw gives one cycle");
		auto phrase = tune(grid, 0.5);
		SongDicer::roll(phrase, time, 3);
		std::printf("    %s\n", SongText(phrase, grid.barQuarters()).text(0).toRawUTF8());
		auto data = std::make_unique<SequencerData>(), again = std::make_unique<SequencerData>();
		data->phrases.set({0, 0}, phrase);
		again->fromXml(*data->toXml());
		const auto kept = again->phrases.get({0, 0});
		return ok & check(kept != nullptr && kept->dice.bols && kept->notes.front().word == phrase.notes.front().word, "they are kept with the project");
	}
}
