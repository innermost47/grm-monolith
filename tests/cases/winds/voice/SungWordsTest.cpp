// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SungWordsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/SyllableSigns.h"
#include "core/player/speech/WordReader.h"
#include "core/rolls/RollSwitch.h"
#include "core/winds/VocalConstants.hpp"
#include "models/sequencer/SequencerData.h"
#include "support/measure/PitchDetector.h"
#include "support/stage/PhraseStage.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		std::string signs(const char *typed)
		{
			std::string all;
			for (const auto &word : WordReader::line(juce::String::fromUTF8(typed)))
				all += (all.empty() ? "" : " ") + (word.holds ? std::string("_") : SyllableSigns::write(word.sounds).toStdString()) + (word.joins ? "-" : "");
			return all;
		}

		bool reads()
		{
			struct Case { const char *typed, *read; };
			constexpr Case CASES[] = {
				{"silver", "s|i|l- v|e|\xc9\xbe"}, {"la la", "l|a| l|a|"}, {"wa- _ ter", "w|a|- _ t|e|\xc9\xbe"}, {"mamama", "m|a|- m|a|- m|a|"}, {"apple", "|a|p- p l|e|"}, {"tabla", "t|a|- b l|a|"},
				{"shaa", "\xca\x83|a|"}, {"ah", "|a|"}, {"mmm", "m||"}, {"baby yo", "b|a|- b|i| j|o|"}, {"\xc3\xa9t\xc3\xa9", "|e|- t|e|"}, {"t\xc9\x94\xcc\x83", "t|\xc9\x94\xcc\x83|"}, {"k\xc9\xaat", "k|\xc9\xaa|t"},
				{"a-e-i", "|a|- |e|- |i|"}, {"na! ma,", "n|a| m|a|"}, {"\xe2\x99\xa5", "||"}, {"", ""}};
			bool ok = true;
			for (const auto &[typed, read] : CASES)
				if (const auto found = signs(typed); found != read)
					ok = check(false, std::string(typed) + " is read " + found + ", not " + read);
			const char *text = "sil-ver wa- _ ter";
			ok &= check(WordReader::text(WordReader::line(text)) == text, "what is written comes back as it was typed: " + WordReader::text(WordReader::line(text)).toStdString());

			Syllable all;
			all.before[0] = {static_cast<std::int8_t>(SpokenSounds::find("p")), true};
			all.vowels[0] = {static_cast<std::int8_t>(SpokenSounds::find("a")), false, true, true, {12, 200}};
			all.after[0] = {static_cast<std::int8_t>(SpokenSounds::find("n"))};
			all.after[0].shape = 100;
			const auto two = SyllableSigns::read("s:0|a:49|");
			ok &= check(two.before[0].shape == 0 && two.vowels[0].shape == 49 && SyllableSigns::write(two) == "s:0|a:49|" && SyllableSigns::read("s|a|").before[0].shape == -1, "an explicit zero differs from following the voice, and old signs still follow it");
			ok &= check(SyllableSigns::read(SyllableSigns::write(all)) == all && SyllableSigns::read("?|\xe2\x99\xa5 zz|") == Syllable{}, "a syllable is kept by its signs, and what is not one is left out");
			int lost = 0;
			for (int s = 0; s < SpokenSounds::count(); ++s)
			{
				Syllable one;
				(SpokenSounds::at(s).vowel ? one.vowels : one.before)[0].which = static_cast<std::int8_t>(s);
				lost += !(SyllableSigns::read(SyllableSigns::write(one)) == one);
			}
			return ok & check(lost == 0, "each of the " + std::to_string(SpokenSounds::count()) + " sounds has a sign of its own");
		}

		Phrase song(const char *words, std::initializer_list<PhraseNote> notes, double length = 4.0)
		{
			Phrase phrase;
			phrase.enabled = phrase.voice = phrase.chords = true; // a blank roll rings together: a mouth never does
			phrase.length = phrase.loopEnd = length;
			phrase.notes = notes;
			const auto said = WordReader::line(words);
			for (std::size_t i = 0; i < phrase.notes.size() && i < said.size(); ++i)
				phrase.notes[i].word = said[i];
			phrase.arrange();
			return phrase;
		}

		struct Heard { double at; int sound; };
		class Singer
		{
		public:
			explicit Singer(const char *preset = "Man Singer") : stage(preset, true, [](Settings &settings)
			{
				settings.values["m1_voice_style"] = static_cast<float>(vocal::Words);
				settings.values["coup_room"] = 3.0f;
				settings.values["coup_furnish"] = 1.0f;
			}) {}
			PhraseStage stage;
			std::vector<Heard> heard;
			std::vector<double> sound;

			void sing(const Phrase &phrase, double quarters, double from = 0.0)
			{
				stage.data->phrases.set({0, 0}, phrase);
				constexpr double STEP = 0.01; // quarters: 5 ms
				for (double at = from; at < from + quarters - 0.5 * STEP; at += STEP)
				{
					stage.play(at, STEP, 64);
					sound.insert(sound.end(), stage.stem.begin(), stage.stem.end()); // the room goes on by itself
					if (const int now = stage.engine->shown().says(0); heard.empty() || heard.back().sound != now)
						heard.push_back({at + STEP, now});
				}
			}
			std::string said() const
			{
				std::string all;
				for (const auto &one : heard)
					all += one.sound < 0 ? (all.empty() ? "" : " ") : SpokenSounds::at(one.sound).symbol;
				return all;
			}
			double when(const char *symbol, int time = 0) const // quarters, or -1
			{
				for (const auto &one : heard)
					if (one.sound >= 0 && one.sound == SpokenSounds::find(symbol) && time-- == 0)
						return one.at;
				return -1.0;
			}
			double level(double from, double to) const // dB, quarters
			{
				double sum = 1e-20;
				const auto a = static_cast<std::size_t>(from * PhraseStage::QUARTER_SAMPLES), b = std::min(sound.size(), static_cast<std::size_t>(to * PhraseStage::QUARTER_SAMPLES));
				for (auto i = a; i < b; ++i)
					sum += sound[i] * sound[i] / static_cast<double>(b - a);
				return 10.0 * std::log10(sum);
			}
			double off(int note, double at) const // cents
			{
				const double hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
				const auto from = sound.begin() + static_cast<std::ptrdiff_t>(at * PhraseStage::QUARTER_SAMPLES);
				return 1200.0 * std::log2(PitchDetector::detect({from, from + 4000}, DEFAULT_SAMPLE_RATE, hz) / hz);
			}
		};

		bool onTheBeat()
		{
			Singer woman("Singer with Words");
			woman.sing(song("ma li", {{0.5, 1.0, 50}, {1.5, 1.0, 55}}), 3.0);
			std::printf("    %s\n", woman.said().c_str());
			Singer one;
			one.sing(song("silver ta", {{0.5, 1.0, 50}, {1.5, 1.0, 55}, {3.0, 0.7, 52}}), 4.0);
			std::printf("    %s\n", one.said().c_str());
			for (const auto &[at, sound] : one.heard)
				std::printf(" %s %.2f", sound < 0 ? "." : SpokenSounds::at(sound).symbol, at);
			std::printf("\n");
			bool ok = check(one.when("s") > 0.1 && one.when("s") < 0.45 && std::abs(one.when("i") - 0.5) < 0.08, "the vowel of a first note is on its beat, its consonant before");
			ok &= check(one.when("v") < 1.5 && one.when("v") > 1.2 && std::abs(one.when("e") - 1.5) < 0.08, "over a note that goes on too");
			ok &= check(std::abs(one.when("a") - 3.0) < 0.08 && one.when("t") > 2.6 && one.when("t") < 3.0, "and after a rest");
			ok &= check(one.level(2.0, 2.4) > -50.0 && one.level(2.88, 2.93) < one.level(2.0, 2.4) - 12.0, "between two words that do not touch, a silence, once the folds have come to rest (" + std::to_string(one.level(2.88, 2.93)) + " dB)");
			ok &= check(std::abs(one.off(50, 1.0)) < 60.0 && std::abs(one.off(55, 2.1)) < 60.0, "each syllable on its own note (" + std::to_string(one.off(50, 1.0)) + ", " + std::to_string(one.off(55, 2.1)) + " cents)");
			return ok;
		}

		bool goesRound()
		{
			Singer one;
			one.sing(song("sa ma", {{0.0, 1.0, 50}, {1.0, 1.0, 52}}, 2.0), 6.0);
			std::printf("    %s\n", one.said().c_str());
			return check(one.when("s", 1) < 2.0 && one.when("s", 1) > 1.6 && std::abs(one.when("a", 2) - 2.0) < 0.08 && one.when("s", 2) < 4.0, "the first word of a loop begins before it comes round");
		}

		// The same change of pitch with and without a rest. Only the joined notes share the vibrato.
		bool flows()
		{
			const auto range = [](bool joined)
			{
				Singer singer;
				const double start = joined ? 4.0 : 6.0;
				singer.sing(song("ma _", {{0.0, 4.0, 55}, {start, 1.0, 57}}, 8.0), start + 1.0);
				double low = 1e6, high = -1e6;
				for (int i = 0; i < 10; ++i)
				{
					const double cents = singer.off(57, start + 0.47 + 0.04 * i);
					low = std::min(low, cents);
					high = std::max(high, cents);
				}
				return high - low;
			};
			const double joined = range(true), apart = range(false);
			return check(joined > apart + 15.0 && joined < 150.0 && apart >= 0.0, "the roll keeps a vowel swinging until a rest: " + std::to_string(joined) + " vs " + std::to_string(apart) + " cents");
		}

		bool holdsOn()
		{
			Singer one;
			one.sing(song("wa- _ ter", {{0.5, 0.5, 50}, {1.0, 1.0, 55}, {2.0, 1.0, 52}}), 4.0);
			std::printf("    %s\n", one.said().c_str());
			Singer cut;
			cut.sing(song("wo _", {{0.5, 0.5, 50}, {2.0, 1.0, 55}}), 4.0);
			std::printf("    %s\n", cut.said().c_str());
			return check(one.when("a", 1) < 0.0 && one.when("t") > 1.7 && std::abs(one.off(55, 1.5)) < 60.0, "one vowel over two notes") & check(std::abs(cut.when("o", 1) - 2.0) < 0.08, "after a rest, the same vowel again");
		}

		bool without()
		{
			Singer one;
			one.sing(song("", {{0.0, 0.5, 50}, {0.5, 0.5, 50}, {1.0, 1.0, 52}}), 3.0);
			const double before = one.level(0.3, 0.45), after = one.level(1.2, 1.6);
			Singer short_;
			short_.sing(song("stra stra stra stra", {{0.0, 0.1, 50}, {0.1, 0.1, 52}, {0.2, 0.1, 50}, {0.3, 0.1, 52}}), 2.0);
			const double tail = short_.level(1.7, 2.0);
			std::printf("    %s, %.1f dB left\n", short_.said().c_str(), tail);
			return check(before > -50.0 && after > -50.0, "notes without a word sing the vowel of the mouth") & check(tail < -45.0, "words too many for their notes hurry, and leave nothing behind");
		}

		bool keeps()
		{
			auto data = std::make_unique<SequencerData>();
			auto phrase = song("silver _ ta", {{0.5, 1.0, 50}, {1.5, 0.5, 55}, {2.0, 0.5, 57}, {3.0, 0.7, 52}});
			phrase.notes[1].word.stress = 0.5f;
			phrase.notes[1].word.chosen = true;
			data->phrases.set({0, 0}, phrase);
			const auto xml = data->toXml();
			auto back = std::make_unique<SequencerData>();
			back->fromXml(*xml);
			const auto read = back->phrases.edit({0, 0});
			auto &steps = data->steps({0, 0, 0});
			const auto grid = data->trackGrid({0, 0});
			const auto piano = RollSwitch::to(RollKind::Piano, &phrase, steps, grid), voice = RollSwitch::to(RollKind::Voice, &piano, steps, grid);
			return check(read.voice && read.notes == phrase.notes, "a session keeps the words, their sounds and their accents") & check(!piano.voice && piano.notes == phrase.notes && voice == phrase, "another roll keeps them too");
		}

		bool quietly()
		{
			PhraseStage stage("Man Singer", true, [](Settings &settings) { settings.values["m1_voice_style"] = static_cast<float>(vocal::Words); });
			stage.data->phrases.set({0, 0}, song("silver ta stra", {{0.5, 1.0, 50}, {1.5, 1.0, 55}, {3.0, 0.7, 52}, {3.7, 0.2, 57}}));
			stage.play(0.0, 0.25, 64);
			stage.play(0.25, 9.0, 64, true);
			return check(stage.allocations == 0, "nothing is allocated while it sings (" + std::to_string(stage.allocations) + ")");
		}
	}

	bool SungWordsTest::run()
	{
		bool ok = reads();
		ok &= keeps();
		ok &= onTheBeat();
		ok &= goesRound();
		ok &= holdsOn();
		ok &= flows();
		ok &= without();
		return ok & quietly();
	}
}
