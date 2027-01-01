// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/MouthTakeTest.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include "core/player/speech/MouthListener.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/rolls/sung/MouthScribe.h"
#include "core/rolls/sung/SungTimes.h"
#include "support/stage/MouthDesk.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int LIPS = 36, VOICE = 37, NOSE = 39, RIDGE = 40, NARROW = 42, SIDES = 44, OO = 48, AH = 53, EE = 59;
		constexpr double QUARTER = 0.5; // s

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		// A mouth under the hands, and whoever writes what it says.
		class Dictation final : public MouthListener
		{
		public:
			explicit Dictation(float voicing = static_cast<float>(Voicing::Poly)) : desk(0, voicing) { desk.hands().tellMouths(this); }
			void moved(int, const MouthMove &move, int note) override { keep(scribe.add({move, now / QUARTER, now / QUARTER, 0, note, false}, QUARTER)); }
			Dictation &down(std::initializer_list<int> keys, float velocity = 0.6f)
			{
				for (int key : keys)
					desk.down(key, velocity);
				return *this;
			}
			Dictation &up(std::initializer_list<int> keys)
			{
				for (int key : keys)
					desk.up(key);
				return *this;
			}
			Dictation &wait(double seconds)
			{
				desk.hear(seconds);
				now += seconds;
				return *this;
			}
			const MouthScribe::Notes &stop()
			{
				keep(scribe.finish({now / QUARTER, now / QUARTER}));
				return notes;
			}
			std::string read() // "ma_s": consonants, vowels, what ends it; "-": a vowel that goes on
			{
				std::string all;
				for (const auto &one : stop())
				{
					const auto add = [&](const Syllable::Group &group)
					{
						for (const auto &sound : group)
							if (sound.which >= 0)
								all += std::string(SpokenSounds::at(sound.which).symbol) + (sound.drawn ? ":" : "");
					};
					all += all.empty() ? "" : " ";
					add(one.word.sounds.before);
					all += one.word.holds ? "-" : "";
					add(one.word.sounds.vowels);
					add(one.word.sounds.after);
				}
				return all;
			}
			double seconds(std::size_t note) const { return QUARTER * (notes[note].to.song - notes[note].from.song); }
			double at(std::size_t note) const { return QUARTER * notes[note].from.song; }
			MouthScribe::Notes notes;

		private:
			void keep(MouthScribe::Notes &&some) { notes.insert(notes.end(), some.begin(), some.end()); }
			MouthDesk desk;
			MouthScribe scribe;
			double now = 0.0;
		};

		bool says(const char *wanted, const char *what, const std::function<void(Dictation &)> &play, const std::function<bool(Dictation &)> &besides = {})
		{
			Dictation one;
			play(one);
			const auto read = one.read();
			const bool right = read == wanted && (!besides || besides(one));
			return check(right, std::string(what) + ": " + read + (read == wanted ? right ? "" : " (not as it was played)" : std::string(" for ") + wanted));
		}
		bool near(double a, double b) { return std::abs(a - b) < 0.012; }
	}

	bool MouthTakeTest::run()
	{
		bool ok = says("ma", "lips shut, then a mouth that opens", [](Dictation &d)
			{ d.wait(0.1).down({LIPS, NOSE}).wait(0.1).down({AH}, 0.9f).wait(0.05).up({LIPS, NOSE}).wait(0.35).up({AH}).wait(0.1); },
			[](Dictation &d) { return near(d.at(0), 0.2) && near(d.seconds(0), 0.4) && d.notes[0].velocity > 0.6f && d.notes[0].key < 60 && d.notes[0].word.text == "ma" && d.notes[0].word.chosen; });
		ok &= says("ma -", "the same vowel on another note goes on", [](Dictation &d)
			{ d.down({62}).down({LIPS, NOSE}).wait(0.1).down({AH}).up({LIPS, NOSE}).wait(0.3).down({64}).up({62}).wait(0.3).up({AH, 64}).wait(0.1); },
			[](Dictation &d) { return d.notes[0].key == 62 && d.notes[1].key == 64 && near(d.at(1), d.at(0) + d.seconds(0)); });
		ok &= says("mas", "a consonant at the end shuts the word", [](Dictation &d)
			{ d.down({62}).down({LIPS, NOSE}).wait(0.1).down({AH}).up({LIPS, NOSE}).wait(0.3).down({RIDGE, NARROW}).up({AH}).wait(0.15).up({62}).up({RIDGE, NARROW}).wait(0.1); },
			[](Dictation &d) { return near(d.seconds(0), 0.3); });
		ok &= says("m", "lips shut on a note, a hum", [](Dictation &d) { d.down({62}).down({LIPS, NOSE}).wait(1.1).up({62}).up({LIPS, NOSE}).wait(0.1); },
			[](Dictation &d) { return d.notes[0].key == 62 && near(d.seconds(0), 1.1) && !d.notes[0].word.sounds.before[0].drawn; });
		ok &= says("s:a", "a consonant that is held is a long one", [](Dictation &d)
			{ d.down({62}).wait(0.05).down({RIDGE, NARROW}).wait(0.5).down({AH}).up({RIDGE, NARROW}).wait(0.3).up({62}).up({AH}).wait(0.1); });
		ok &= says("bla", "two consonants, one after the other, open on one vowel", [](Dictation &d)
			{ d.down({62}).down({LIPS, VOICE}).wait(0.1).up({LIPS}).down({RIDGE, SIDES}).wait(0.1).down({AH}).up({VOICE, RIDGE, SIDES}).wait(0.3).up({62}).up({AH}).wait(0.1); });
		ok &= says("ma ma", "the same syllable twice is two", [](Dictation &d)
			{ d.down({AH}); for (int n = 0; n < 2; ++n) d.down({LIPS, NOSE}).wait(0.1).up({LIPS, NOSE}).wait(0.3); d.up({AH}).wait(0.1); });
		ok &= says("a i", "one vowel, then another that stays", [](Dictation &d) { d.down({62}).down({AH}).wait(0.4).down({EE}).up({AH}).wait(0.4).up({EE}).up({62}).wait(0.1); });
		{
			Dictation d;
			d.down({62}).down({AH}).wait(0.3);
			ok &= check(d.stop().size() == 1 && near(d.seconds(0), 0.3) && d.stop().size() == 1, "whatever is held as the take ends is kept, once");
		}
		{
			Dictation d;
			d.down({60, 64, 67}).down({LIPS, NOSE}).wait(0.1).down({AH}).up({LIPS, NOSE}).wait(0.4).up({60, 64, 67, AH}).wait(0.1);
			ok &= check(!d.stop().empty() && d.notes[0].word.sounds.before[0].which == SpokenSounds::find("m"), "several notes held say it on the last one: " + d.read());
		}
		// Read again, in the order they were said: what ends a word may be said on the last of its notes.
		Phrase phrase;
		phrase.length = phrase.loopEnd = 8.0;
		Dictation d;
		d.down({62}).down({LIPS, NOSE}).wait(0.1).down({AH}).up({LIPS, NOSE}).wait(0.3).down({64}).up({62}).wait(0.3).down({RIDGE, NARROW}).up({AH}).wait(0.15).up({64}).up({RIDGE, NARROW}).wait(0.1);
		for (const auto &one : d.stop())
		{
			PhraseNote note{one.from.position, one.to.position - one.from.position, one.key, one.velocity};
			note.word = one.word;
			phrase.notes.push_back(note);
		}
		std::string order;
		for (const auto &sound : SungTimes::of(phrase, QUARTER))
			order += sound.held ? "-" : sound.sound < 0 ? "a" : SpokenSounds::at(sound.sound).symbol;
		return ok & check(order == "ma-s", "written over two notes, its last consonant is heard at the end: " + order);
	}
}
