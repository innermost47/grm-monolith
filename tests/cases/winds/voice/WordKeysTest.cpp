// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/WordKeysTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include "core/player/speech/WordReader.h"
#include "core/rolls/sung/KeyTextKeeper.h"
#include "core/rolls/sung/SongText.h"
#include "support/measure/AllocationTracker.h"
#include "support/stage/MouthDesk.hpp"

namespace grmtest
{
	namespace
	{
		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		// Keys that sing a song of so many lines, that no note has.
		class Reader
		{
		public:
			explicit Reader(const char *song, Voicing voicing = Voicing::Mono) : desk(0, static_cast<float>(voicing))
			{
				desk.hands().singFrom(&texts);
				write(song);
				set(vocal::MOUTH_KEYS_ID, 0.0f);
				set(vocal::WORD_KEYS_ID, 1.0f);
			}
			void set(const std::string &knob, float value)
			{
				desk.set(knob, value);
				desk.turn();
			}
			void write(const char *song)
			{
				Phrase phrase;
				SongText::setPage(phrase, 4.0, juce::StringArray::fromLines(juce::String::fromUTF8(song)));
				texts.set(0, KeyTextKeeper::read(phrase, 4.0));
			}
			std::string sing(int key, double held = 0.35, double after = 0.25)
			{
				desk.down(key);
				desk.hear(held);
				desk.up(key);
				desk.hear(after);
				return desk.said();
			}
			KeyTexts texts;
			MouthDesk desk;
		};

		// The second key is too young for a new vibrato. Measure the one carried over from the first.
		bool flows(bool overlap)
		{
			Reader r("ma li", Voicing::MonoLegato);
			r.set(vocal::TIED_KEYS_ID, 0.0f);
			r.set(vocal::VIBRATO_ID, 90.0f);
			r.desk.down(55);
			r.desk.hear(overlap ? 1.9 : 1.88);
			if (!overlap)
			{
				r.desk.up(55);
				r.desk.hear(0.02);
			}
			r.desk.down(57);
			if (overlap)
				r.desk.up(55);
			r.desk.hear(0.25);
			double low = 1e6, high = -1e6;
			for (int i = 0; i < 12; ++i)
			{
				r.desk.hear(0.02);
				const double cents = r.desk.off(57, 0.05, 1);
				low = std::min(low, cents);
				high = std::max(high, cents);
			}
			const auto words = r.desk.said();
			r.desk.up(57);
			r.desk.hear(0.6);
			return check(words == "mali" && high > 20.0 && low < -20.0 && high - low < 260.0 && r.desk.over(),
				std::string(overlap ? "overlapping keys" : "keys 20 ms apart") + " share a vibrato, then stop: " + words + ", " + std::to_string(low) + " to " + std::to_string(high) + " cents");
		}

		// One key, the same word and the same singer. Only the vowel gesture changes.
		bool pronunciation()
		{
			const auto level = [](float close, int local)
			{
				Reader r("");
				Phrase phrase;
				phrase.spelling = Spelling::French;
				phrase.notes = {{0.0, 1.0, 55, 0.7f}};
				phrase.notes[0].word = WordReader::line("lait", phrase.spelling).front();
				phrase.notes[0].word.sounds.vowels[0].shape = static_cast<std::int8_t>(local);
				r.texts.set(0, KeyTextKeeper::read(phrase, 4.0));
				r.set("voice_e_close", close);
				r.desk.down(55);
				r.desk.hear(0.55);
				return r.desk.level(0.25);
			};
			const double open = level(0.0f, -1), closed = level(100.0f, -1), own = level(100.0f, 0);
			return check(open > -70.0 && closed > -70.0 && std::abs(open - closed) > 0.01 && std::abs(open - own) < 0.001,
				"when the keys sing lait, Close E changes the sound and a local zero restores it: " + std::to_string(open) + ", " + std::to_string(closed) + ", " + std::to_string(own) + " dB");
		}

		bool reads()
		{
			Reader r("ma lin\nso tek");
			std::string all;
			for (const int key : {50, 53, 55, 50, 52})
				all += r.sing(key) + " ";
			bool ok = check(all == "ma lin so tek ma ", "a key, a syllable, whole to its last consonant, and the song begins again: " + all);
			r.desk.down(57);
			r.desk.hear(0.8);
			ok &= check(std::abs(r.desk.off(57)) < 60.0, "at the height of the key (" + std::to_string(r.desk.off(57)) + " cents)");
			ok &= check(r.texts.now(0) == 1 && r.texts.next(0) == 2, "who looks knows which one is sung, and the next");
			r.desk.up(57);
			r.desk.hear(0.3);
			r.desk.said();
			r.texts.go(0, 3);
			ok &= check(r.sing(50) == "tek", "a syllable that was chosen comes first");
			r.desk.hear(1.0);
			return ok & check(r.desk.over() && r.texts.now(0) == KeyTexts::NONE, "and nothing goes on once the keys are up");
		}

		// A note shorter than its syllable: it is said whole all the same, and those that follow stay clear and on time.
		bool taps()
		{
			bool ok = true;
			for (const auto voicing : {Voicing::Mono, Voicing::MonoLegato, Voicing::Poly})
			{
				Reader r("tek lin so", voicing);
				std::string all;
				for (const int key : {50, 53, 55})
					all += r.sing(key, 0.03, 0.5) + " ";
				ok &= check(all == "tek lin so ", "keys that are only tapped say whole syllables: " + all);
				ok &= check(r.desk.over(), "and nothing goes on after them");
				r.desk.said();
				for (const int key : {50, 53, 55, 50, 53, 55})
				{
					r.desk.down(key);
					r.desk.hear(0.05);
					r.desk.up(key);
					r.desk.hear(0.13);
				}
				r.desk.hear(0.4);
				const auto quick = r.desk.said();
				if (voicing == Voicing::Poly) // each has a mouth of its own, and only the last one is shown
					continue;
				ok &= check(quick == "teklinsoteklinso", "five or six a second too, none cut and none lost: " + quick);
				for (const int key : {50, 53, 55, 50, 53})
					r.sing(key, 0.04, 0.06);
				r.desk.said();
				r.desk.down(55);
				double came = 0.0;
				std::string last;
				for (; came < 0.6 && last.find('o') == std::string::npos; came += 0.01)
				{
					r.desk.hear(0.01);
					last += r.desk.said();
				}
				r.desk.hear(0.8);
				ok &= check(came < 0.28 && std::abs(r.desk.off(55)) < 60.0, "after ten a second, the next vowel is there " + std::to_string(came) + " s after its key, at its height: " + last);
				r.desk.up(55);
				r.desk.hear(0.5);
			}
			return ok;
		}

		bool holds()
		{
			bool ok = true;
			for (const auto voicing : {Voicing::Mono, Voicing::MonoLegato, Voicing::Poly})
			{
				Reader r("ma lin so", voicing);
				r.desk.down(50);
				r.desk.hear(0.4);
				r.desk.down(53);
				r.desk.hear(0.3);
				r.desk.up(50);
				r.desk.hear(0.3);
				const auto held = r.desk.said();
				const double off = r.desk.off(53);
				r.desk.up(53);
				r.desk.hear(0.3);
				r.desk.said();
				ok &= check(held == "ma" && std::abs(off) < 60.0 && r.sing(55) == "lin", "a tied key holds the vowel at its own height: " + held + ", " + std::to_string(off) + " cents");
				r.set(vocal::TIED_KEYS_ID, 0.0f);
				r.desk.hear(0.5);
				r.desk.said();
				r.desk.down(50);
				r.desk.hear(0.35);
				r.desk.down(53);
				r.desk.hear(0.35);
				const auto two = r.desk.said();
				r.desk.up(50);
				r.desk.up(53);
				r.desk.hear(0.4);
				ok &= check(two == "soma", "or says what follows: " + two);
			}
			return ok;
		}

		bool chords()
		{
			Reader r("ma lin so", Voicing::Poly);
			for (const int key : {48, 52, 55})
			{
				r.desk.down(key);
				r.desk.hear(0.01);
			}
			r.desk.hear(0.3);
			const int notes = r.desk.notes();
			const auto said = r.desk.said();
			for (const int key : {48, 52, 55})
				r.desk.up(key);
			r.desk.hear(0.3);
			r.desk.said();
			return check(notes == 3 && said == "ma" && r.sing(50) == "lin", "a chord is one syllable, said by all");
		}

		bool rests()
		{
			Reader r("ma lin so\nteka ro");
			r.sing(50);
			r.desk.hear(1.5);
			r.desk.said();
			const auto first = r.sing(50);
			bool ok = check(first == "te", "after a rest, the next line begins: " + first);
			r.sing(50);
			r.sing(50);
			r.desk.hear(1.5);
			r.desk.said();
			ok &= check(r.sing(50) == "ma", "a line that was said to its end is not left out");
			r.set(vocal::REST_LINE_ID, 0.0f);
			r.desk.hear(1.5);
			r.desk.said();
			return ok & check(r.sing(50) == "lin", "unless a rest is only a rest");
		}

		bool changes()
		{
			Reader r("");
			r.desk.down(50);
			r.desk.hear(0.4);
			const bool sung = r.desk.level(0.1) > -60.0;
			r.desk.up(50);
			r.desk.hear(0.3);
			bool ok = check(sung, "without a word, the vowel of the mouth");
			r.write("ma lin so");
			r.desk.said();
			r.desk.down(50);
			r.desk.hear(0.3);
			r.write("ta");
			r.desk.hear(0.2);
			r.desk.up(50);
			r.desk.hear(0.3);
			ok &= check(r.desk.said() == "ma" && r.sing(50) == "ta", "another song under a key that is held is for the next one");
			r.desk.down(50);
			r.desk.hear(0.2);
			r.set(vocal::WORD_KEYS_ID, 0.0f);
			r.desk.hear(0.1);
			r.desk.up(50);
			r.desk.hear(1.0);
			ok &= check(r.desk.over(), "keys that are notes again leave nothing behind");
			r.set(vocal::WORD_KEYS_ID, 1.0f);
			r.desk.said();
			r.desk.down(50);
			r.desk.hear(0.2);
			r.set(vocal::MOUTH_KEYS_ID, 1.0f);
			r.desk.up(50);
			r.desk.hear(1.0);
			ok &= check(r.desk.over(), "nor do keys that become a mouth");
			r.set(vocal::MOUTH_KEYS_ID, 0.0f);
			juce::AudioBuffer<float> buffer(2, MouthDesk::BLOCK);
			AllocationTracker::begin();
			for (int i = 0; i < 3000; ++i)
			{
				if (i % 300 == 0)
					r.desk.hands().noteOn(50 + i / 300, 0.5f);
				if (i % 300 == 200)
					r.desk.hands().noteOff(50 + i / 300);
				buffer.clear();
				r.desk.hands().render(buffer);
			}
			const auto made = AllocationTracker::end();
			return ok & check(made == 0, "nothing is allocated while the keys sing");
		}
	}

	bool WordKeysTest::run() { return reads() & pronunciation() & flows(true) & flows(false) & taps() & holds() & chords() & rests() & changes(); }
}
