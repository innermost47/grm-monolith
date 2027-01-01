// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SongDiceTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/WordReader.h"
#include "core/rolls/sung/KeyTextKeeper.h"
#include "core/rolls/sung/SongText.h"
#include "core/rolls/sung/SungSheet.h"
#include "core/rolls/tongue/SongDicer.h"
#include "core/rolls/tongue/SongRenewer.h"
#include "core/rolls/tongue/SoundShares.h"
#include "core/rolls/tongue/TongueMaker.h"
#include "core/rolls/tongue/WordCoiner.h"
#include "models/sequencer/SequencerData.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Scheme = RhymeScheme;

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}
		constexpr double BAR = 4.0;
		const SongDicer::Time TIME{};

		// Four bars; quavers, and a note that stays at the end of each.
		Phrase tune(int bars = 4)
		{
			Phrase p;
			p.enabled = p.voice = true;
			p.length = p.loopEnd = BAR * bars;
			for (int bar = 0; bar < bars; ++bar)
				for (const auto &[at, length] : {std::pair{0.0, 0.5}, {0.5, 0.5}, {1.0, 1.0}, {2.0, 0.5}, {2.5, 1.5}})
					p.notes.push_back({BAR * bar + at, length, 57, 0.7f});
			p.arrange();
			return p;
		}
		std::vector<std::string> page(const Phrase &phrase)
		{
			const SongText text(phrase, BAR);
			std::vector<std::string> lines;
			for (int i = 0; i < text.lines(); ++i)
				lines.push_back(text.text(i).toStdString());
			return lines;
		}
		Syllable endOf(const Phrase &phrase, int line) { return SongText(phrase, BAR).words(line).back().sounds; }
		bool rhyme(const Phrase &p, int a, int b) { return WordCoiner::rhymes(endOf(p, a), endOf(p, b)); }

		bool tongues()
		{
			constexpr int COUNT = 1500;
			int without = 0, twice = 0, mixed = 0, nasal = 0, rounded = 0, voiced = 0, lonely = 0;
			const auto y = TongueMaker::soundsOf("y").front(), b = TongueMaker::soundsOf("b").front(), pp = TongueMaker::soundsOf("p").front(), oral = TongueMaker::soundsOf("\xc3\xa3").front();
			for (int i = 0; i < COUNT; ++i)
			{
				const auto t = TongueMaker::draw(static_cast<std::uint32_t>(i * 7919));
				without += t.vowels.size() < 3 || t.onsets.size() < 6 || t.words.size() < 8 || t.small.size() < 3;
				twice += !(t == TongueMaker::draw(static_cast<std::uint32_t>(i * 7919)));
				const auto has = [&](std::int8_t sound) { return std::find(t.onsets.begin(), t.onsets.end(), Tongue::Sounds{sound}) != t.onsets.end(); };
				rounded += std::find(t.vowels.begin(), t.vowels.end(), y) != t.vowels.end();
				nasal += std::find(t.vowels.begin(), t.vowels.end(), oral) != t.vowels.end();
				voiced += has(b);
				lonely += has(b) && !has(pp);
				if (!t.agrees)
					continue;
				for (const auto &word : t.words)
				{
					bool front = false, back = false;
					for (const auto &one : word.said)
					{
						const std::string v = SpokenSounds::at(one.vowels[0].which).symbol;
						front |= v == "i" || v == "e" || v == "y";
						back |= v == "u" || v == "o";
					}
					mixed += front && back;
				}
			}
			const auto near = [&](int count, double share) { return std::abs(count / static_cast<double>(COUNT) - share) < 0.04; };
			bool ok = check(without == 0, "a tongue always has enough to speak (" + std::to_string(without) + ")");
			ok &= check(twice == 0, "the same throw, the same tongue");
			ok &= check(near(rounded, SoundShares::of("y")) && near(nasal, SoundShares::of("\xc3\xa3")) && near(voiced, SoundShares::of("b")), "a sound is as rare as it is among languages: y " + std::to_string(rounded) + ", a nasal a " + std::to_string(nasal) + ", b " + std::to_string(voiced) + " of " + std::to_string(COUNT));
			ok &= check(lonely == 0, "no b without a p");
			return ok & check(mixed == 0, "vowels that agree never mix the front and the back");
		}

		bool verses()
		{
			bool ok = true;
			for (const auto &[scheme, pairs, apart] : {std::tuple{Scheme::AABB, std::vector<std::pair<int, int>>{{0, 1}, {2, 3}}, "AABB"}, {Scheme::ABAB, {{0, 2}, {1, 3}}, "ABAB"}, {Scheme::AABA, {{0, 1}, {0, 3}}, "AABA"}})
			{
				int broken = 0, poor = 0, over = 0, strong = 0, struck = 0, places = 0, beats = 0;
				for (unsigned seed = 0; seed < 60; ++seed)
				{
					auto p = tune();
					p.dice.scheme = scheme;
					SongDicer::roll(p, TIME, seed);
					for (const auto &[a, b] : pairs)
					{
						broken += !rhyme(p, a, b);
						poor += SongText(p, BAR).words(a).back() == SongText(p, BAR).words(b).back() && page(p)[static_cast<std::size_t>(a)] == page(p)[static_cast<std::size_t>(b)];
					}
					over += !p.waiting.empty() || std::any_of(p.notes.begin(), p.notes.end(), [](const PhraseNote &n) { return n.word.none() || n.word.holds || n.word.sounds.vowels[0].which < 0; });
					for (const auto &n : p.notes)
					{
						const bool leans = std::fmod(n.start, 2.0) == 0.0;
						++places;
						beats += leans;
						struck += n.word.stress > 0.0f;
						strong += leans && n.word.stress > 0.0f;
					}
				}
				ok &= check(broken == 0, std::string(apart) + ": its lines rhyme (" + std::to_string(broken) + " do not)");
				ok &= check(poor == 0, "without being said twice");
				ok &= check(over == 0, "a syllable on each note, none left over");
				ok &= check(strong * places > 1.4 * struck * beats, "words are struck where the music leans: " + std::to_string(strong) + " of " + std::to_string(struck) + ", for " + std::to_string(beats) + " places of " + std::to_string(places));
			}
			return ok;
		}

		bool lines()
		{
			auto p = tune();
			SongDicer::roll(p, TIME, 3);
			const auto first = page(p);
			p.dice.kept = {1};
			SongDicer::roll(p, TIME, 4);
			auto now = page(p);
			bool ok = check(now[1] == first[1] && now[0] != first[0] && now[2] != first[2] && rhyme(p, 0, 1), "a line that is locked stays, and the one above it takes its rhyme: " + now[0] + " / " + now[1]);
			SongDicer::roll(p, TIME, 5, 2);
			const auto last = page(p);
			ok &= check(last[0] == now[0] && last[1] == now[1] && last[2] != now[2] && last[3] == now[3] && rhyme(p, 2, 3), "one line alone, that still rhymes: " + last[2] + " / " + last[3]);
			int same = 0;
			for (unsigned seed = 0; seed < 200; ++seed)
			{
				auto small = tune(2);
				small.notes.resize(seed % 2 == 0 ? 7 : 6); // two syllables, or one, to answer a line that stays
				small.arrange();
				SongDicer::roll(small, TIME, seed);
				const auto was = page(small)[1];
				SongDicer::roll(small, TIME, seed + 1000, 1);
				same += page(small)[1] == was;
			}
			int alike = 0;
			for (unsigned seed = 0; seed < 100; ++seed)
			{
				auto now = tune(1);
				SongDicer::roll(now, TIME, seed);
				const auto was = now;
				SongDicer::roll(now, TIME, seed + 5000);
				for (std::size_t i = 0; i < now.notes.size(); ++i)
					alike += now.notes[i].word == was.notes[i].word;
			}
			ok &= check(alike < 50, "another verse is really another one: " + std::to_string(alike) + " syllables of 500 are the same");
			ok &= check(same == 0, "another line is never the same one (" + std::to_string(same) + " of 200)");
			{
				// Under a song, four by four, whether the roll has their bars or not.
				auto longer = tune();
				SongDicer::roll(longer, TIME, 21);
				longer.dice.kept = {0, 2};
				const auto short_ = page(longer);
				bool right = SongDicer::more(longer, TIME, 22) == 4 && SongDicer::more(longer, TIME, 23) == 8;
				const SongText whole(longer, BAR);
				for (int i = 0; i < 4; ++i)
					right &= whole.text(i).toStdString() == short_[static_cast<std::size_t>(i)];
				for (int i = 4; i < 12; ++i)
					right &= whole.text(i).isNotEmpty() && whole.waiting(i) > 0;
				ok &= check(right && whole.lines() == 12 && longer.dice.kept == std::set<int>{0, 2} && rhyme(longer, 4, 5) && rhyme(longer, 10, 11), "four more lines at a time, that rhyme, under those that stay");
				Phrase bare;
				bare.length = 2.0 * BAR;
				ok &= check(SongDicer::more(bare, TIME, 24) == 0 && SongText(bare, BAR).lines() == 4, "on a bare page, the first verse");
				for (int i = 0; i < 200 && SongDicer::hasRoom(longer, TIME); ++i)
					SongDicer::more(longer, TIME, static_cast<std::uint32_t>(i));
				ok &= check(SongText(longer, BAR).lines() == SungWord::MOST_LINES && !SongDicer::hasRoom(longer, TIME), "until the page is full");
			}
			p.dice.kept = {0, 1, 2, 3};
			const auto before = p;
			SongDicer::roll(p, TIME, 6);
			ok &= check(p == before, "with every line locked, nothing changes");

			// A song of somebody: its own line gives the rhyme, whatever its language.
			auto own = tune();
			SongText::setLine(own, BAR, 0, WordReader::line("the moon is low now"));
			own.dice.kept = {0};
			SongDicer::roll(own, TIME, 8);
			ok &= check(page(own)[0] == "the moon is low now" && rhyme(own, 0, 1), "written words can be answered: " + page(own)[0] + " / " + page(own)[1]);

			auto quick = tune(1);
			quick.notes.push_back({3.9, 0.1, 59, 0.7f});
			quick.notes[4].length = 1.4;
			quick.arrange();
			SongDicer::roll(quick, TIME, 9);
			ok &= check(quick.notes.back().word.holds && !quick.notes[4].word.holds, "a note too short for a syllable holds the vowel");

			auto rest = tune();
			rest.notes.erase(rest.notes.begin() + 5, rest.notes.begin() + 10);
			rest.arrange();
			SongDicer::roll(rest, TIME, 10);
			ok &= check(page(rest)[1].empty() && !page(rest)[2].empty() && rest.waiting.empty(), "a bar without a note stays silent");

			Phrase bare;
			bare.voice = true;
			bare.length = bare.loopEnd = 16.0;
			SongDicer::roll(bare, TIME, 11);
			ok &= check(bare.waiting.size() == 32 && page(bare).size() == 4, "without a note, the words wait for the keys: " + page(bare)[0]);
			auto one = tune(1);
			one.notes.resize(1);
			one.arrange();
			SongDicer::roll(one, TIME, 12);
			return ok & check(!one.notes[0].word.none(), "a single note has its word");
		}

		bool kept()
		{
			int counts = 0, sounds = 0, all = 0;
			for (unsigned seed = 0; seed < 40; ++seed)
			{
				auto p = tune();
				SongDicer::roll(p, TIME, seed);
				const SongText text(p, BAR);
				for (int i = 0; i < 4; ++i)
				{
					const auto own = text.words(i), read = WordReader::line(text.text(i));
					counts += own.size() != read.size();
					for (std::size_t k = 0; k < std::min(own.size(), read.size()); ++k)
					{
						++all;
						sounds += own[k].sounds == read[k].sounds;
					}
				}
			}
			bool ok = check(counts == 0 && sounds > 0.8 * all, "its spelling is read back as it is said: " + std::to_string(sounds) + " of " + std::to_string(all));
			auto data = std::make_unique<SequencerData>();
			auto p = tune();
			p.dice.scheme = Scheme::AABA;
			p.dice.renews = true;
			p.dice.kept = {0, 3};
			SongDicer::roll(p, TIME, 21);
			data->phrases.set({0, 0, 0}, p);
			const auto saved = data->phrases.edit({0, 0, 0});
			const auto xml = data->toXml();
			auto back = std::make_unique<SequencerData>();
			back->fromXml(*xml);
			const auto read = back->phrases.edit({0, 0, 0});
			ok &= check(read.dice == saved.dice && page(read) == page(saved), "a project keeps the tongue, the words and what is locked");
			auto other = read;
			SongDicer::roll(other, TIME, 22);
			auto same = saved;
			SongDicer::roll(same, TIME, 22);
			ok &= check(page(other) == page(same), "and goes on in the same tongue");
			for (auto *tag : xml->getChildIterator())
				juce::ignoreUnused(tag);
			const auto spoiled = juce::parseXML(xml->toString().replace("vowels=\"", "vowels=\"? ").replace("struck=\"1\"", "struck=\"99\""));
			auto odd = std::make_unique<SequencerData>();
			odd->fromXml(*spoiled);
			auto still = odd->phrases.edit({0, 0, 0});
			SongDicer::roll(still, TIME, 23);
			return ok & check(still.dice.tongue != nullptr && still.waiting.empty(), "what it does not know in a file is left out");
		}

		// The dice of the notes draw another rhythm under a song.
		bool carried()
		{
			auto p = tune(2);
			SongText::setPage(p, BAR, {"ma li _ na so", "te ka"});
			auto other = tune(2);
			other.notes.erase(other.notes.begin() + 1, other.notes.begin() + 3);
			other.arrange();
			SongText::carry(p, other, BAR);
			const auto now = page(other);
			bool ok = check(now[0] == "ma li _ na so" && now[1] == "te ka", "other notes under a song: each line stays on its bar: " + now[0] + " / " + now[1]);
			return ok & check(other.waiting.size() == 2 && other.notes.back().word.holds, "what has no note waits, and the last vowel goes on");
		}

		// A melody with a note too few cuts a word in two: its end waits, and it is still one word.
		bool cut()
		{
			auto p = tune(2);
			SongText::setPage(p, BAR, {"ma li ka-ngu", "te-ro ka"});
			auto shorter = tune(2);
			shorter.notes.erase(shorter.notes.begin() + 1, shorter.notes.begin() + 3);
			shorter.arrange();
			SongText::carry(p, shorter, BAR);
			const auto same = [](const std::vector<std::string> &now) { return now[0] == "ma li ka-ngu" && now[1] == "te-ro ka"; };
			const auto now = page(shorter);
			bool ok = check(same(now) && shorter.waiting.size() == 1, "a word whose end has no note keeps its hyphen, and the next line its words: " + now[0] + " / " + now[1]);

			auto data = std::make_unique<SequencerData>();
			data->phrases.set({0, 0, 0}, shorter);
			auto back = std::make_unique<SequencerData>();
			back->fromXml(*data->toXml());
			ok &= check(same(page(back->phrases.edit({0, 0, 0}))), "a project keeps it");

			auto again = tune(2);
			SongText::carry(shorter, again, BAR);
			ok &= check(same(page(again)) && again.waiting.empty() && again.notes[3].word.text == "ngu", "the notes come back, and the word is whole on them");

			// A note that is added at the end takes what waits, and the word goes on over the bar as any other.
			auto last = tune(1);
			SongText::setPage(last, BAR, {"ma li na so ka-ngu"});
			last.length = last.loopEnd = 2.0 * BAR;
			last.notes.push_back({BAR, 0.5, 57, 0.7f});
			last.arrange();
			SungSheet::settle(last, BAR);
			return ok & check(last.waiting.empty() && page(last)[0] == "ma li na so ka-ngu", "a note that is added takes the end of the word: " + page(last)[0]);
		}

		// The words of a loop that turns: the playhead goes by, and the thread of the interface follows it as it can.
		bool turns()
		{
			auto data = std::make_unique<SequencerData>();
			KeyTexts texts;
			SongRenewer renewer(*data, texts);
			const PatternId id{0, 0, 0};
			auto p = tune(2);
			SongDicer::roll(p, TIME, 31);
			p.dice.renews = true;
			p.dice.kept = {1};
			data->phrases.set(id, p);
			data->heard[0].store(id.index());
			const auto at = [&](double position) { data->phrasePositions[0].store(position); renewer.follow(false); return page(data->phrases.edit(id)); };
			const auto first = page(p);
			bool ok = check(at(0.1) == first, "stopped, nothing turns");
			data->isPlaying.store(true);
			ok &= check(at(0.1) == first && at(0.3) == first, "what is being sung stays");
			at(1.2);
			const auto half = data->phrases.edit(id);
			ok &= check(!(half.notes[0].word == p.notes[0].word && half.notes[1].word == p.notes[1].word) && half.notes[2].word == p.notes[2].word && half.notes[4].word == p.notes[4].word, "what has been sung is written for the turn to come");
			const auto second = at(7.9);
			ok &= check(second[0] != first[0] && second[1] == first[1], "once round, another verse; the line that is locked stays: " + second[0] + " / " + second[1]);
			ok &= check(at(0.05) == second, "and that is what the next turn sings");
			ok &= check(rhyme(data->phrases.edit(id), 0, 1), "it still rhymes");
			at(4.5);
			ok &= check(at(0.1)[0] != second[0], "each turn has its own");
			// A hand writes behind the playhead: it is sung before it goes.
			at(2.6);
			auto written = data->phrases.edit(id);
			SongText::setLine(written, BAR, 0, WordReader::line("ma ma ma ma ma"));
			data->phrases.set(id, written);
			at(2.7);
			at(6.0);
			ok &= check(at(0.1)[0] == "ma ma ma ma ma", "what a hand has just written is sung once");
			renewer.follow(true);
			const auto still = page(data->phrases.edit(id));
			data->phrasePositions[0].store(6.0);
			renewer.follow(true);
			ok &= check(page(data->phrases.edit(id)) == still, "nothing turns under a take");
			auto shut = data->phrases.edit(id);
			shut.locked[NOTE_LANE] = true;
			data->phrases.set(id, shut);
			at(0.2);
			ok &= check(at(6.0) == still, "nor in a roll that is locked");

			// The keys go round a text that no note has.
			Phrase bare;
			bare.voice = true;
			bare.length = bare.loopEnd = 4.0;
			SongDicer::roll(bare, TIME, 41);
			bare.dice.renews = true;
			data->phrases.set(id, bare);
			data->isPlaying.store(false);
			renewer.follow(false);
			const auto said = page(data->phrases.edit(id));
			for (int i = 0; i < 7; ++i)
			{
				texts.tell(0, i, i + 1);
				renewer.follow(false);
			}
			ok &= check(page(data->phrases.edit(id)) == said, "the keys are on their way");
			texts.tell(0, 7, 0);
			renewer.follow(false);
			return ok & check(page(data->phrases.edit(id)) != said, "they have said the last word: another verse");
		}
	}

	bool SongDiceTest::run() { return tongues() & verses() & lines() & kept() & carried() & cut() & turns(); }
}
