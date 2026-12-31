// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/BreathingTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "core/player/BreathConstants.hpp"
#include "core/player/Physiques.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		class Player
		{
		public:
			explicit Player(const char *preset, int habit, int samples = RENDER_BLOCK_SIZE) : block(RENDER_CHANNELS, samples)
			{
				for (const auto &[id, value] : PresetSound::load(preset))
					settings.values[id] = value;
				settings.values["m1_breathing"] = static_cast<float>(habit);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				solve();
			}
			void set(const std::string &id, double value)
			{
				settings.values[id] = static_cast<float>(value);
				solve();
			}
			void press(int key) { engine->noteOn(key, 0.8f); }
			void lift(int key) { engine->noteOff(key); }
			void write(int key) { engine->pressSequencerKey(0, key, 0.8f); } // the track of the same module
			// How loud it is at the end, dB; `seen`: the breath along the way.
			double wait(double seconds, std::vector<BreathReading> *seen = nullptr)
			{
				double level = 0.0;
				for (int n = 0; n < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / block.getNumSamples()) + 1; ++n)
				{
					block.clear();
					engine->render(block);
					level = block.getRMSLevel(0, 0, block.getNumSamples());
					if (seen != nullptr)
						seen->push_back(breath());
				}
				return 20.0 * std::log10(level + 1e-9);
			}
			BreathReading breath() const { return engine->shown().breath(0); }
			double air() const { return breath().air; }
			Engine &sound() { return *engine; }

		private:
			void solve()
			{
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				engine->updateModel(*model);
			}
			Settings settings = ParameterRegistry::defaults();
			std::unique_ptr<Model> model = std::make_unique<Model>();
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			juce::AudioBuffer<float> block;
		};

		constexpr double STEP = RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE;

		bool phraseAndPause(const char *preset, int key)
		{
			Player who(preset, RunsOut);
			who.wait(0.01);
			const double full = who.air();
			who.press(key);
			who.wait(1.5);
			const double first = who.air();
			who.lift(key);
			who.press(key + 2);
			who.wait(1.5);
			const double second = who.air();
			who.lift(key + 2);
			std::printf("  %s: %.2f of the lungs, %.2f after a note, %.2f after two\n", preset, full, first, second);
			bool ok = check(first < full - 0.01 && second < first - 0.01, "the second note goes on with the air the first one has left");
			std::vector<BreathReading> pause;
			who.wait(6.0, &pause);
			double fastest = 0.0, drawn = 0.0;
			bool breathed = false, blew = false;
			for (std::size_t i = 1; i < pause.size(); ++i)
			{
				const double flow = (pause[i].air - pause[i - 1].air) * physique::PEOPLE[SingerMan].vitalCapacity / STEP;
				fastest = std::max(fastest, flow);
				drawn = std::max(drawn, static_cast<double>(pause[i].air));
				breathed |= pause[i].inhaling;
				blew |= pause[i].blowing && i * STEP > 1.0;
			}
			std::printf("  in the pause: back to %.2f, %.1f l/s at the fastest\n", drawn, 1000.0 * fastest);
			ok &= check(breathed && !blew && drawn > full - 0.05, "they fill their lungs again in the pause");
			return ok & check(fastest < 4.0e-3, "no faster than somebody does");
		}

		bool shortPause()
		{
			const auto after = [](double pause)
			{
				Player who("Bansuri", RunsOut);
				who.press(69);
				who.wait(5.0);
				who.lift(69);
				const double before = who.air();
				who.wait(pause);
				return who.air() - before;
			};
			const double little = after(0.25), more = after(0.6), most = after(3.0);
			std::printf("  a pause of 0.25, 0.6 and 3 s brings %.2f, %.2f and %.2f back\n", little, more, most);
			return check(little < more - 0.02 && more <= most + 0.11, "a short pause brings little air");
		}

		bool together()
		{
			const auto spent = [](std::vector<int> keys)
			{
				Player who("Bansuri", RunsOut);
				who.set("m1_voicing", 0);
				who.wait(0.01);
				const double before = who.air();
				for (const int key : keys)
					who.press(key);
				who.wait(1.5);
				return before - who.air();
			};
			const double one = spent({69}), two = spent({69, 74});
			std::printf("  one note spends %.3f, two %.3f\n", one, two);
			return check(two > 1.5 * one, "two notes at once are blown from the same chest");
		}

		bool handAndTrack()
		{
			const auto spent = [](bool hand, bool track)
			{
				Player who("Bansuri", RunsOut);
				who.wait(0.01);
				const double before = who.air();
				if (hand)
					who.press(69);
				if (track)
					who.write(74);
				who.wait(1.5);
				return before - who.air();
			};
			const double hand = spent(true, false), track = spent(false, true), both = spent(true, true);
			std::printf("  the hand spends %.3f, the track %.3f, both %.3f\n", hand, track, both);
			return check(track > 0.01 && both > 1.3 * std::max(hand, track), "the hand and the track of a module share its player");
		}

		// Rendered offline, or in the blocks of another host.
		bool anyBlock()
		{
			const auto after = [](int samples)
			{
				Player who("Bansuri", RunsOut, samples);
				const auto exactly = [&](int blocks) { who.wait((blocks * 4096 - samples / 2) / DEFAULT_SAMPLE_RATE); }; // they all stop at the same sample
				exactly(20);
				who.press(69);
				exactly(40);
				who.lift(69);
				exactly(4); // in the middle of the breath they take
				return who.air();
			};
			const double small = after(64), usual = after(512), large = after(4096);
			std::printf("  in blocks of 64, 512 and 4096: %.5f, %.5f and %.5f\n", small, usual, large);
			return check(std::abs(small - usual) < 0.01 && std::abs(large - usual) < 0.01, "the breath is the same whatever the blocks");
		}

		bool atRest()
		{
			Player who("Didgeridoo", CircularBreath);
			std::vector<BreathReading> seen;
			who.wait(8.0, &seen);
			float least = 1.0f, most = 0.0f;
			int turns = 0;
			for (std::size_t i = 1; i < seen.size(); ++i)
			{
				least = std::min(least, seen[i].air);
				most = std::max(most, seen[i].air);
				turns += seen[i].inhaling && !seen[i - 1].inhaling;
			}
			std::printf("  nobody plays: from %.2f to %.2f, %d breaths in 8 s\n", least, most, turns);
			bool ok = check(turns == 2 && most - least > 0.05f && most - least < 0.15f, "they breathe quietly before they play");
			who.press(36);
			std::vector<BreathReading> played;
			who.wait(12.0, &played);
			float low = 1.0f;
			for (const auto &one : played)
				low = std::min(low, one.air);
			who.lift(36);
			who.wait(3.0);
			std::printf("  a drone of 12 s: %.2f at the lowest, %.2f after a pause\n", low, who.air());
			return ok & check(low > 0.1f && who.air() > 0.6, "a didgeridoo takes its breath again in a pause");
		}

		bool endless()
		{
			Player who("Bansuri", EndlessBreath);
			who.press(69);
			who.wait(3.0);
			return check(who.breath().endless && std::abs(who.air() - breath::FULL) < 1e-6, "an endless breath spends nothing, and says so");
		}

		// What changes under a note leaves nobody without air, nor in the middle of a breath for ever.
		bool nothingStuck()
		{
			Player who("Bansuri", RunsOut);
			bool gasped = false;
			who.press(69);
			for (int i = 0; i < 4000 && !gasped; ++i)
			{
				who.wait(STEP * 0.5);
				gasped = who.breath().inhaling;
			}
			bool ok = check(gasped, "a long note runs out of breath");
			who.lift(69); // in the middle of that breath
			who.wait(4.0);
			who.press(71);
			ok &= check(who.wait(0.5) > -60.0 && who.breath().blowing, "let go in the middle of a breath, the next note sounds");
			who.set("m1_singer", SingerWoman);
			ok &= check(who.wait(0.3) > -60.0 && who.air() > 0.0 && who.air() <= 1.0, "somebody else goes on with as much air");
			who.sound().reset();
			who.wait(0.05);
			ok &= check(who.air() > breath::FULL - 0.02, "after a panic, their lungs are full");
			who.set("m1_exciter", ExciterStrike);
			who.wait(0.2);
			return ok & check(!who.breath().present(), "nobody blows a tube that is struck");
		}
	}

	bool BreathingTest::run()
	{
		bool ok = phraseAndPause("Bansuri", 69);
		ok &= phraseAndPause("Clarinet", 62);
		ok &= phraseAndPause("Man Singer", 52);
		ok &= shortPause();
		ok &= together();
		ok &= handAndTrack();
		ok &= anyBlock();
		ok &= atRest();
		ok &= endless();
		return ok & nothingStuck();
	}
}
