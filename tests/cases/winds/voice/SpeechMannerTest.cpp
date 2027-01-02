// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/SpeechMannerTest.h"
#include <cstdio>
#include <future>
#include <string>
#include "core/player/speech/Utterance.h"
#include "support/stage/BareMouth.hpp"
#include "support/stage/WordSinger.hpp"

namespace grmtest
{
	namespace
	{
		constexpr const char *PEOPLE[] = {"man", "woman", "child"};
		constexpr double PLAIN = 900.0;	   // Pa
		constexpr double LATEST = 0.15;	   // s: a voice that is not back by then is missed (it took 0.28 s, or never came)
		constexpr double NEARLY = 8.0;	   // dB under the vowel once it is settled

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}
		std::string number(double x) { return std::to_string(static_cast<int>(std::lround(x))); }

		MouthOrder held(const char *sign, double amount, int local = -1)
		{
			auto network = std::make_unique<OrganNetwork>();
			Diction mouth;
			mouth.start(0, *network);
			SpeechManner how;
			const int sound = SpokenSounds::find(sign), path = SpokenSounds::path(sound);
			if (path >= 0)
				how.pronunciation[static_cast<std::size_t>(path)] = amount;
			mouth.speaks(how);
			mouth.say({sound, 0.0, Diction::UNKNOWN, false, false, {}, local});
			for (int ms = 0; ms < 200; ++ms)
				mouth.next({});
			return mouth.next({});
		}

		bool pronunciation()
		{
			bool valid = true;
			for (std::size_t i = 0; i < std::size(PRONUNCIATIONS); ++i)
			{
				const auto &p = PRONUNCIATIONS[i];
				valid &= SpokenSounds::path(SpokenSounds::find(p.from)) == static_cast<int>(i) && SpokenSounds::variant(static_cast<int>(i), false) >= 0
					&& (!p.via || SpokenSounds::variant(static_cast<int>(i), true) >= 0);
			}
			if (!check(valid, "each pronunciation joins existing gestures"))
				return false;
			const auto jaw = [](double amount, int local = -1) { return held("\xc9\x9b", amount, local).organs.jaw; };
			const double open = jaw(0.0), middle = jaw(0.5), closed = jaw(1.0);
			bool ok = check(open > middle && middle > closed && std::abs(closed - held("e", 0.0).organs.jaw) < 1e-6, "lait closes continuously to the vowel of les");
			ok &= check(jaw(1.0, 0) == open && jaw(0.0, 100) == closed && jaw(0.0, 50) == middle, "a note can keep its own vowel at either end or in between");
			auto network = std::make_unique<OrganNetwork>();
			Diction mouth;
			mouth.start(0, *network);
			const int vowel = SpokenSounds::find("\xc9\x9b");
			mouth.say({vowel, 0.0, Diction::UNKNOWN});
			SpeechManner how;
			const auto move = [&](double value)
			{
				how.pronunciation[static_cast<std::size_t>(SpokenSounds::path(vowel))] = value;
				mouth.speaks(how);
				for (int ms = 0; ms < 300; ++ms)
					mouth.next({});
				return mouth.next({}).organs.jaw;
			};
			const double start = move(0.0), turned = move(1.0), back = move(0.0);
			ok &= check(turned < start && back > turned && mouth.sound() == vowel, "a held vowel closes and opens again without a new note");
			const auto roll = [](double amount) { return held("\xca\x81", amount).flutter.near; };
			return ok & check(roll(0.0) == 0.0 && roll(0.5) == 0.0 && roll(0.75) > 0.0 && roll(0.75) < roll(1.0), "the tongue begins to roll beyond the middle");
		}

		bool unhurried()
		{
			auto network = std::make_unique<OrganNetwork>();
			Diction mouth;
			mouth.start(0, *network);
			Utterance words;
			const auto wait = [&](int ms) { while (ms-- > 0) mouth.next({}); };
			const auto note = syllable({}, {"a"}, {"t", "\xca\x81"});
			words.begin(mouth, note, Utterance::AT_ONCE);
			wait(300);
			const double left = words.finish(mouth);
			wait(5);
			words.begin(mouth, syllable({"m"}, {"i"}), 0.35);
			wait(static_cast<int>(1000.0 * left) - 15);
			const bool end = mouth.sound() == SpokenSounds::find("\xca\x81");
			wait(260);
			const bool begins = mouth.sound() == SpokenSounds::find("i");
			mouth.start(0, *network);
			words.reset();
			words.begin(mouth, syllable({}, {"a"}, {"l"}), Utterance::AT_ONCE);
			wait(50);
			words.finish(mouth);
			wait(25);
			words.begin(mouth, syllable({}, {"i"}), Utterance::AT_ONCE);
			wait(30);
			const bool vowel = mouth.sound() == SpokenSounds::find("a");
			wait(50);
			const bool consonant = mouth.sound() == SpokenSounds::find("l");
			wait(55);
			return check(end && begins && vowel && consonant && mouth.sound() == SpokenSounds::find("i"), "a release keeps the whole ending when the next beat or key allows it");
		}

		// A vowel, a consonant, a vowel.
		std::unique_ptr<BareMouth> crossed(int who, const char *consonant, const char *vowel, double push, const SpeechManner &manner = {}, double velum = 0.0)
		{
			auto mouth = std::make_unique<BareMouth>(who);
			mouth->manner = manner;
			mouth->gesture.velum = velum;
			const int a = SpokenSounds::find("a"), c = SpokenSounds::find(consonant);
			const double to = 0.3 + 1.1 * SpokenSounds::at(c).seconds;
			mouth->says().say({a, 0.0, 0.3});
			mouth->says().say({c, 0.3, to});
			mouth->says().say({SpokenSounds::find(vowel), to, Diction::UNKNOWN});
			mouth->speak(0.8, push);
			return mouth;
		}

		std::string late(int who)
		{
			std::string told;
			for (const char *vowel : {"u", "i", "a"})
				for (const double push : {600.0, PLAIN, 1400.0})
					for (const char *consonant : {"p", "t", "k", "b", "d", "\xc9\xa1", "s"})
					{
						const auto mouth = crossed(who, consonant, vowel, push);
						const double to = 0.3 + 1.1 * SpokenSounds::at(SpokenSounds::find(consonant)).seconds, back = mouth->since(to - 0.02, mouth->level(0.74, 0.79) - NEARLY);
						if (back - to > LATEST || mouth->level(0.74, 0.79) < -60.0)
							told += std::string(" ") + PEOPLE[who] + " " + consonant + vowel + " at " + number(push) + " Pa: " + number(1000.0 * (back - to)) + " ms;";
					}
			return told;
		}

		// From a silence, when the first syllable is heard, and how loud it bursts.
		std::pair<double, double> first(double ready, double attack)
		{
			BareMouth mouth(1);
			mouth.manner.ready = ready;
			mouth.manner.attack = attack;
			Utterance words;
			words.begin(mouth.says(), syllable({"t"}, {"a"}), Utterance::AT_ONCE, ready);
			mouth.speak(0.4, PLAIN);
			return {1000.0 * mouth.since(0.0, -40.0), mouth.level(0.0, 0.25)};
		}

		// Whether the tip is at its place for the l while the back of the tongue still shuts the mouth.
		bool together()
		{
			BareMouth mouth(1);
			const int a = SpokenSounds::find("a"), g = SpokenSounds::find("\xc9\xa1"), l = SpokenSounds::find("l");
			mouth.says().say({a, 0.0, 0.2});
			mouth.says().say({g, 0.2, 0.29});
			mouth.says().say({l, 0.29, 0.36});
			mouth.says().say({a, 0.36, Diction::UNKNOWN});
			mouth.speak(0.28, PLAIN);
			const auto &does = mouth.person().does();
			const double back = does.strokes[SpokenSounds::at(g).with].amount, tip = does.strokes[SpokenSounds::at(l).with].amount;
			return check(back > 0.5 && tip > 0.25, "in gl, the tip rises for the l while the back of the tongue still shuts: " + number(100.0 * back) + " % and " + number(100.0 * tip) + " %");
		}
	}

	bool SpeechMannerTest::run()
	{
		std::future<std::string> slow[3];
		for (int who = 0; who < 3; ++who)
			slow[who] = std::async(std::launch::async, late, who);
		bool ok = true;
		SpeechManner leaks;
		leaks.seal = 0.0;
		const auto behind = [&](const SpeechManner &manner) { return crossed(1, "k", "a", PLAIN, manner, 0.4)->level(0.33, 0.37); };
		const double open = behind(leaks), shut = behind({});
		ok &= check(shut < open - 6.0, "with the soft palate lowered, a k still shuts the nose: " + number(shut) + " dB behind it, not " + number(open));
		const auto before = first(0.0, 0.0), ready = first(1.0, 0.0), struck = first(0.0, 1.0);
		ok &= check(ready.first < before.first - 20.0, "a ready mouth is heard after " + number(ready.first) + " ms, not " + number(before.first));
		ok &= check(struck.second > before.second + 2.0, "the belly throws the syllable " + number(struck.second - before.second) + " dB louder");
		ok &= together();
		ok &= pronunciation();
		ok &= unhurried();
		std::string told;
		for (auto &one : slow)
			told += one.get();
		return ok & check(told.empty(), "the voice is back after each consonant on u, i and a, for three people and three breaths" + told);
	}
}
