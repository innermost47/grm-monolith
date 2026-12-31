// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/MouthKeysTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/Engine.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/People.hpp"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"
#include "models/modules/Settings.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/measure/PitchDetector.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 48000.0;
		constexpr int BLOCK = 48;
		// The keys, by what they do.
		constexpr int LIPS = 36, VOICE = 37, TEETH = 38, NOSE = 39, RIDGE = 40, BEHIND = 41, NARROW = 42, PALATE = 43, SIDES = 44, SOFT = 45, ROLL = 46, THROAT = 47,
					  OO = 48, BREATH = 49, OH = 50, DRAW = 51, AH = 53, EE = 59;

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		class Desk
		{
		public:
			explicit Desk(int singer = 0, float voicing = static_cast<float>(Voicing::Poly)) : settings(ParameterRegistry::defaults()), model(std::make_unique<Model>()), engine(std::make_unique<Engine>()), buffer(2, BLOCK)
			{
				for (const auto &[id, value] : PresetSound::load("Man Singer"))
					settings.values[id] = value;
				set(vocal::STYLE_ID, static_cast<float>(vocal::Words));
				set(vocal::SINGER_ID, static_cast<float>(singer));
				set(vocal::MOUTH_KEYS_ID, 1.0f);
				set("voicing", voicing);
				settings.values["coup_room"] = 3.0f; // small and furnished, or its echo hides that a voice is over
				settings.values["coup_furnish"] = 1.0f;
				engine->prepare(RATE, BLOCK);
				turn();
			}
			void set(const std::string &knob, float value) { settings.values["m1_" + knob] = value; }
			void turn() // the knobs as they are now
			{
				NetworkSolver::solve(settings, RATE, *model);
				engine->updateModel(*model);
			}
			void down(int key, float velocity = 0.5f) { engine->noteOn(key, velocity); }
			void up(int key) { engine->noteOff(key); }
			void hear(double seconds)
			{
				for (int i = static_cast<int>(seconds * RATE / BLOCK); i > 0; --i)
				{
					buffer.clear();
					engine->render(buffer);
					heard.insert(heard.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
					const int now = engine->shown().says(0);
					if (now >= 0 && (sounds.empty() || sounds.back() != now))
						sounds.push_back(now);
				}
			}
			std::string said() // since the last time it was asked
			{
				std::string all;
				for (int one : sounds)
					all += SpokenSounds::at(one).symbol;
				sounds.clear();
				return all;
			}
			double level(double last) const // dB, of the last seconds
			{
				double sum = 1e-20;
				const auto from = heard.end() - static_cast<std::ptrdiff_t>(last * RATE);
				for (auto i = from; i != heard.end(); ++i)
					sum += *i * *i / (last * RATE);
				return 10.0 * std::log10(sum);
			}
			double off(int note, double last = 0.06) const // cents
			{
				const double hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
				double sum = 0.0; // over a vibrato
				for (int k = 0; k < 9; ++k)
				{
					const auto end = heard.end() - static_cast<std::ptrdiff_t>(0.02 * k * RATE);
					sum += 1200.0 * std::log2(PitchDetector::detect({end - static_cast<std::ptrdiff_t>(last * RATE), end}, RATE, hz) / hz) / 9.0;
				}
				return sum;
			}
			// The voice is over; what is left is the room, that dies away.
			bool over()
			{
				const bool left = notes() == 0;
				const double tail = level(0.1);
				hear(0.6);
				const double later = level(0.1);
				if (!left || (later > tail - 12.0 && later > -100.0))
					std::printf("    %d notes left, %.1f then %.1f dB\n", notes(), tail, later);
				return left && (later <= tail - 12.0 || later <= -100.0);
			}
			int notes() const
			{
				int count = 0;
				for (int v = 0; v < RENDER_VOICES; ++v)
					count += engine->shown().note(0, v) >= 0.0f;
				return count;
			}
			Engine &hands() { return *engine; }

		private:
			Settings settings;
			std::unique_ptr<Model> model;
			std::unique_ptr<Engine> engine;
			juce::AudioBuffer<float> buffer;
			std::vector<double> heard;
			std::vector<int> sounds;
		};

		bool table()
		{
			const auto &all = MouthTable::all();
			int there = 0, lost = 0;
			for (int row = 0; row < MouthTable::ROWS; ++row)
				for (int column = 0; column < MouthTable::COLUMNS; ++column)
					for (const bool sung : {false, true})
					{
						const int sound = sung ? all.at(row, column).sung : all.at(row, column).silent;
						if (sound < 0)
							continue;
						++there;
						const auto stroke = all.find(sound);
						const int again = all.soundOf(MouthTable::strokeOf(MouthTable::placesOf(stroke), MouthTable::waysOf(stroke)));
						if (again != sound)
						{
							++lost;
							std::printf("    %s is played %s\n", SpokenSounds::at(sound).symbol, SpokenSounds::at(again).symbol);
						}
					}
			int unnamed = 0;
			for (int s = 0; s < SpokenSounds::count(); ++s)
				if (!SpokenSounds::at(s).vowel && all.find(s).column == MouthTable::NONE)
				{
					++unnamed;
					std::printf("    %s is on no key\n", SpokenSounds::at(s).symbol);
				}
			bool always = true;
			for (unsigned places = 0; places < 1u << MouthKey::PLACES; ++places)
				for (unsigned ways = 0; ways < 1u << MouthKey::WAYS; ++ways)
					always &= all.soundOf(MouthTable::strokeOf(places, ways)) != MouthTable::NONE;
			return check(there > 60 && lost == 0, std::to_string(there) + " consonants, each under the fingers that the table shows")
				& check(always, "and whatever fingers are down, a sound") & check(unnamed <= 2, "all but two of those the mouth knows are on the keys"); // a tap is a short roll, and a rounded j lies between two keys
		}

		bool speaks(int who)
		{
			Desk desk(who);
			desk.down(LIPS);
			desk.hear(0.15);
			const double shut = desk.level(0.05);
			desk.down(AH);
			desk.hear(0.4);
			desk.up(LIPS);
			desk.hear(0.2);
			const double open = desk.level(0.1);
			bool ok = check(desk.said() == "pa", "lips, then a vowel: pa") & check(open - shut > 20.0, "nothing is heard while the mouth is shut (" + std::to_string(open - shut) + " dB)");
			const int height = people::STRESSED[who] - static_cast<int>(people::PLAIN_BELOW);
			ok &= check(std::abs(desk.off(height)) < 40.0, "it speaks at the height of whoever it is (" + std::to_string(desk.off(height)) + " cents)");
			desk.down(NOSE);
			desk.hear(0.005);
			desk.down(LIPS);
			desk.hear(0.1);
			const double hum = desk.level(0.05);
			desk.up(LIPS);
			desk.up(NOSE);
			desk.hear(0.2);
			const auto said = desk.said();
			ok &= check(said.find("m") != std::string::npos && said.back() == 'a', "a consonant under a held vowel comes back to it: " + said) & check(hum > open - 30.0, "and an m hums");
			desk.up(AH);
			desk.hear(1.5);
			return ok & check(desk.over(), "all the keys up, silence");
		}

		bool corrects()
		{
			Desk desk;
			desk.down(RIDGE); // three fingers that land one after the other
			desk.hear(0.01);
			desk.down(NARROW);
			desk.hear(0.01);
			desk.down(VOICE);
			desk.hear(0.1);
			desk.down(EE);
			desk.hear(0.2);
			const auto z = desk.said();
			for (const int key : {RIDGE, NARROW, VOICE, EE})
				desk.up(key);
			desk.hear(0.6);
			desk.said();
			desk.down(AH); // the vowel a little before its consonant
			desk.hear(0.02);
			desk.down(SOFT);
			desk.hear(0.4);
			const auto ka = desk.said();
			return check(z.size() >= 2 && z.substr(z.size() - 2) == "zi", "fingers that land one by one make one consonant: " + z) & check(ka.size() >= 2 && ka.substr(ka.size() - 2) == "ka", "a vowel that came first still comes last: " + ka);
		}

		// The nose is the consonant's, or the vowel's: never both by accident.
		bool hums()
		{
			Desk desk;
			desk.down(NOSE);
			desk.down(LIPS);
			desk.hear(0.1);
			desk.down(AH); // the left hand has not moved yet
			desk.hear(0.2);
			const auto ma = desk.said();
			desk.up(LIPS);
			desk.up(NOSE);
			desk.hear(0.2);
			const auto still = desk.said();
			desk.down(NOSE);
			desk.hear(0.2);
			const auto nasal = desk.said();
			desk.down(RIDGE);
			desk.hear(0.1);
			desk.up(RIDGE);
			desk.hear(0.2);
			const auto after = desk.said();
			desk.up(NOSE);
			desk.hear(0.2);
			const auto plain = desk.said();
			return check(ma == "ma" && still == "a", "m, then a, the nose still held: " + ma + still) & check(nasal == "a\xc3\xa3" || nasal == "\xc3\xa3", "the nose pressed on a vowel is the vowel's: " + nasal)
				& check(after.size() >= 3 && after.substr(after.size() - 2) == "\xc3\xa3" && after.find('n') != std::string::npos, "and stays with it over an n: " + after) & check(plain.back() == 'a', "until it comes up: " + plain);
		}

		bool ends()
		{
			Desk desk;
			desk.down(AH);
			desk.hear(0.3);
			desk.down(RIDGE);
			desk.hear(0.02);
			desk.up(AH);
			desk.hear(0.1);
			desk.up(RIDGE);
			desk.hear(0.05);
			const double burst = desk.level(0.05);
			desk.hear(1.0);
			const auto said = desk.said();
			return check(said == "at", "a consonant after the vowel ends the word: " + said) & check(burst > -60.0 && desk.over(), "and lets go");
		}

		bool sings()
		{
			Desk desk;
			desk.down(LIPS);
			desk.down(NOSE);
			desk.hear(0.06);
			desk.down(AH);
			desk.down(62, 0.7f);
			desk.hear(0.7);
			bool ok = check(std::abs(desk.off(62)) < 40.0, "with a note, it sings it (" + std::to_string(desk.off(62)) + " cents)");
			desk.up(LIPS);
			desk.up(NOSE);
			desk.up(AH);
			desk.hear(0.2);
			ok &= check(desk.notes() == 1, "the note holds the vowel once its key is up");
			desk.said();
			desk.down(NARROW);
			desk.down(BEHIND);
			desk.down(RIDGE);
			desk.hear(0.15);
			desk.up(RIDGE);
			desk.up(BEHIND);
			desk.up(NARROW);
			desk.hear(0.3);
			const auto sha = desk.said();
			ok &= check(sha.size() > 2 && sha.back() == 'a' && sha.find("\xca\x83") != std::string::npos, "a consonant over a held note goes back to its vowel: " + sha);
			desk.up(62);
			desk.hear(1.2);
			ok &= check(desk.over(), "the last note up, silence");

			desk.down(AH);
			for (const int key : {60, 64, 67})
				desk.down(key);
			desk.hear(0.4);
			const int three = desk.notes();
			desk.up(64);
			desk.hear(0.3);
			const int two = desk.notes();
			desk.up(60);
			desk.up(67);
			desk.hear(0.4);
			const int kept = desk.notes();
			desk.up(AH);
			desk.hear(1.2);
			return ok & check(three == 3 && two == 2 && kept == 1 && desk.over(), "notes held together are as many mouths, and the vowel keeps the last: " + std::to_string(three) + ", " + std::to_string(two) + ", " + std::to_string(kept));
		}

		// A low voice sings an octave under its keys, and speaks where it always did.
		bool lower()
		{
			Desk desk;
			desk.set(keyrange::OCTAVE_ID, static_cast<float>(keyrange::OCTAVES - 1));
			desk.turn();
			desk.down(AH);
			const auto average = [&](int note) // of a second: a voice wavers
			{
				double sum = 0.0;
				for (int k = 0; k < 5; ++k)
				{
					desk.hear(0.2);
					sum += desk.off(note) / 5.0;
				}
				return sum;
			};
			desk.hear(0.4); // it begins under its note, as anyone does
			const double spoken = average(people::STRESSED[0] - static_cast<int>(people::PLAIN_BELOW));
			desk.down(62, 0.7f);
			desk.hear(0.4);
			const double sung = average(50);
			return check(std::abs(spoken) < 40.0 && std::abs(sung) < 40.0, "the octave of the keys moves the melody and not the speech (" + std::to_string(spoken) + ", " + std::to_string(sung) + " cents)");
		}

		bool letsGo()
		{
			bool ok = true;
			for (const char *knob : {vocal::MOUTH_KEYS_ID, vocal::STYLE_ID, "geom"})
			{
				Desk desk;
				desk.down(LIPS);
				desk.down(AH);
				desk.down(64);
				desk.hear(0.3);
				desk.set(knob, 0.0f);
				desk.turn();
				desk.hear(0.2);
				for (const int key : {LIPS, AH, 64})
					desk.up(key);
				desk.hear(1.0);
				ok &= check(desk.over(), std::string("nothing is stuck when this changes under the fingers: ") + knob);
			}
			return ok;
		}

		// The map of the vowels: each at its own place, and nothing but steps too small to hear between them.
		bool map()
		{
			int lost = 0;
			double farthest = 0.0;
			for (int i = 0; i < VowelMap::count(); ++i)
			{
				lost += VowelMap::nearest(VowelMap::spot(i)) != VowelMap::vowel(i);
				for (int who = 0; who < SINGER_COUNT; ++who)
				{
					double organs[SpokenSound::ORGANS + 1];
					VowelMap::stand(who, VowelMap::spot(i), organs);
					for (int q = 0; q < SpokenSound::ORGANS; ++q)
						farthest = std::max(farthest, std::abs(organs[q] - SpokenSounds::at(VowelMap::vowel(i)).stands[who][q]));
				}
			}
			double step = 0.0;
			for (int down = 0; down < 256; down += 5)
				for (int across = 0; across < 255; ++across)
				{
					double here[SpokenSound::ORGANS + 1], next[SpokenSound::ORGANS + 1];
					VowelMap::stand(0, {static_cast<std::uint8_t>(across), static_cast<std::uint8_t>(down)}, here);
					VowelMap::stand(0, {static_cast<std::uint8_t>(across + 1), static_cast<std::uint8_t>(down)}, next);
					for (int q = 0; q < SpokenSound::ORGANS; ++q)
						step = std::max(step, std::abs(next[q] - here[q]));
				}
			bool ok = check(lost == 0 && farthest < 0.05, "a vowel of the map is that vowel (" + std::to_string(farthest) + " of an organ's way at most)") & check(step < 0.12, "and one place is close to the next (" + std::to_string(step) + ")");

			Desk desk;
			StepTouch touch;
			touch.byMouth = touch.placed = true;
			const auto from = VowelMap::spotOf(SpokenSounds::find("i")), to = VowelMap::spotOf(SpokenSounds::find("a"));
			for (int k = 0; k <= 20; ++k) // the same key goes on: a finger that slides
			{
				const auto at = [&](int a, int b) { return static_cast<std::uint8_t>(a + (b - a) * k / 20); };
				touch.vowel = {at(from.across, to.across), at(from.down, to.down)};
				desk.hands().ask(0, AH, 0.5f, touch);
				desk.hear(k == 0 ? 0.3 : 0.03);
			}
			desk.hear(0.2);
			const auto said = desk.said();
			desk.hands().leave(0, AH);
			desk.hear(1.2);
			return ok & check(said.front() == 'i' && said.back() == 'a' && said.size() > 2 && desk.notes() == 0, "a finger that slides from i to a goes through those between: " + said) & check(desk.over(), "and leaves nothing behind");
		}

		bool quickly()
		{
			Desk desk;
			const int keys[] = {LIPS, VOICE, NOSE, RIDGE, NARROW, AH, 62, SOFT, EE, BREATH, OO, SIDES, ROLL, THROAT, DRAW, PALATE, TEETH, OH, 65};
			AllocationTracker::begin();
			unsigned seed = 7;
			bool held[128] = {};
			auto &engine = desk.hands();
			juce::AudioBuffer<float> buffer(2, BLOCK);
			AllocationTracker::end();
			AllocationTracker::begin();
			double most = 0.0;
			for (int i = 0; i < 4000; ++i)
			{
				seed = seed * 1664525u + 1013904223u;
				if (seed >> 28 < 5)
				{
					const int key = keys[(seed >> 8) % std::size(keys)];
					held[key] ? engine.noteOff(key) : engine.noteOn(key, 0.6f);
					held[key] = !held[key];
				}
				buffer.clear();
				engine.render(buffer);
				most = std::max(most, static_cast<double>(buffer.getMagnitude(0, BLOCK)));
			}
			const auto allocated = AllocationTracker::end();
			for (int key = 0; key < 128; ++key)
				if (held[key])
					engine.noteOff(key);
			desk.hear(1.2);
			return check(allocated == 0, "nothing is allocated while it speaks") & check(std::isfinite(most) && most < 2.0, "four seconds of fingers at random stay a voice (" + std::to_string(most) + ")")
				& check(desk.over(), "and leave nothing behind");
		}
	}

	bool MouthKeysTest::run()
	{
		bool ok = table();
		for (int who = 0; who < SINGER_COUNT; ++who)
			ok &= speaks(who);
		ok &= corrects();
		ok &= hums();
		ok &= ends();
		ok &= sings();
		ok &= letsGo();
		ok &= lower();
		ok &= map();
		ok &= quickly();
		return ok;
	}
}
