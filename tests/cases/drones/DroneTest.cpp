// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drones/DroneTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/drones/DroneConstants.hpp"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int MELODY = 0, HOLDER = 1;
		constexpr int LOW_KEY = 36, HIGH_KEY = 38, LOW = 45, HIGH = 57;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// A melody on one module, two drones on another, and somebody at the keyboard.
		class Piper
		{
		public:
			explicit Piper(int start)
			{
				for (int m : {MELODY, HOLDER})
				{
					set(m, "geom", GEOM_CLOSED_TUBE);
					set(m, "exciter", ExciterReed);
				}
				set(HOLDER, drones::ON_ID, 1);
				set(HOLDER, drones::START_ID, start);
				set(HOLDER, drones::AFTER_ID, 0.5);
				place(0, LOW_KEY, LOW);
				place(1, HIGH_KEY, HIGH);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				solve();
			}
			void set(int module, const std::string &suffix, double value) { settings.values.at(ParameterRegistry::modulePrefix(module) + suffix) = static_cast<float>(value); }
			void place(int drone, int key, int note)
			{
				set(HOLDER, drones::keyId(drone), key + 1);
				set(HOLDER, drones::noteId(drone), note + 1);
			}
			void solve()
			{
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				engine->updateModel(*model);
			}
			void press(int key) { engine->noteOn(key, 0.8f); }
			void lift(int key) { engine->noteOff(key); }
			void tap(int key)
			{
				press(key);
				wait(0.02);
				lift(key);
				wait(0.05);
			}
			void wait(double seconds)
			{
				for (int n = 0; n < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE) + 1; ++n)
				{
					block.clear();
					engine->render(block);
				}
			}
			// The notes that a module holds, from the lowest.
			std::vector<int> held(int module) const
			{
				std::vector<int> notes;
				for (int v = 0; v < RENDER_VOICES; ++v)
					if (const float note = engine->shown().note(module, v); note >= 0.0f)
						notes.push_back(static_cast<int>(std::lround(note)));
				std::sort(notes.begin(), notes.end());
				return notes;
			}
			bool holds(std::vector<int> notes) const { return held(HOLDER) == notes; }
			Engine &sound() { return *engine; }

		private:
			Settings settings = ParameterRegistry::defaults();
			std::unique_ptr<Model> model = std::make_unique<Model>();
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			juce::AudioBuffer<float> block{RENDER_CHANNELS, RENDER_BLOCK_SIZE};
		};

		bool fromKeys()
		{
			Piper who(drones::FromKeys);
			bool ok = check(who.holds({}), "nothing sounds by itself");
			who.tap(LOW_KEY);
			ok &= check(who.holds({LOW}), "a key starts its drone, which goes on once the key is up");
			who.tap(HIGH_KEY);
			ok &= check(who.holds({LOW, HIGH}), "the next key adds its own");
			who.press(70);
			who.wait(0.1);
			ok &= check(who.holds({LOW, HIGH}) && who.held(MELODY) == std::vector<int>{70}, "the melody is played over them, by the other module alone");
			who.lift(70);
			who.wait(1.0);
			ok &= check(who.holds({LOW, HIGH}), "and they stay after it");
			who.tap(LOW_KEY);
			ok &= check(who.holds({HIGH}), "the key pressed again stops its drone, and no other");
			for (int i = 0; i < 6; ++i)
			{
				who.press(HIGH_KEY);
				who.lift(HIGH_KEY);
			}
			who.wait(0.05);
			ok &= check(who.holds({HIGH}), "six times in a row, as fast as can be, it is where it was");
			return ok;
		}

		bool withPlaying()
		{
			Piper who(drones::WithPlaying);
			who.press(LOW_KEY);
			who.wait(0.1);
			bool ok = check(who.holds({LOW}) && who.held(MELODY).empty(), "a key that starts a drone plays nothing else, and brings no other in");
			who.lift(LOW_KEY);
			who.press(70);
			who.wait(0.1);
			ok &= check(who.holds({LOW, HIGH}), "they enter with the first note");
			who.tap(HIGH_KEY);
			ok &= check(who.holds({LOW}), "one is stopped by its key while the melody goes on");
			who.lift(70);
			who.wait(0.2);
			who.press(72);
			who.wait(0.4);
			ok &= check(who.holds({LOW}), "a short rest does not stop them, nor bring back the one that was silenced");
			who.lift(72);
			who.wait(0.35);
			ok &= check(who.holds({LOW}), "they hold a while after the last note");
			who.wait(0.4);
			ok &= check(who.holds({}), "then leave");
			who.press(70);
			who.wait(0.1);
			ok &= check(who.holds({LOW, HIGH}), "and all enter again with the next one");
			return ok;
		}

		bool changes()
		{
			Piper who(drones::FromKeys);
			who.tap(LOW_KEY);
			who.place(0, LOW_KEY, LOW + 2);
			who.solve();
			who.wait(0.05);
			bool ok = check(who.holds({LOW + 2}), "another note under a drone that sounds: it goes there");
			who.place(1, LOW_KEY, LOW + 2);
			who.solve();
			who.tap(LOW_KEY);
			ok &= check(who.holds({LOW + 2}), "two drones on one key, on one note, are one sound");
			who.place(1, LOW_KEY, HIGH);
			who.solve();
			who.wait(0.05);
			ok &= check(who.holds({LOW + 2, HIGH}), "then each has its own note again");
			who.set(HOLDER, drones::noteId(0), 0);
			who.set(HOLDER, drones::noteId(1), 0);
			who.solve();
			who.wait(0.05);
			ok &= check(who.holds({}), "without a note there is no drone");
			who.place(0, LOW_KEY, LOW);
			who.solve();
			who.wait(0.05);
			who.set(HOLDER, drones::ON_ID, 0);
			who.solve();
			who.wait(0.05);
			ok &= check(who.holds({}), "switched off, nothing is left");
			who.press(70);
			who.wait(0.1);
			ok &= check(who.holds({70}), "and the module plays its keys as any other");
			return ok;
		}

		bool stops()
		{
			Piper who(drones::FromKeys);
			who.tap(LOW_KEY);
			who.sound().reset();
			who.wait(0.1);
			bool ok = check(who.holds({}), "a panic stops them");
			who.tap(LOW_KEY);
			ok &= check(who.holds({LOW}), "and their keys start them again at once");
			who.set(HOLDER, "geom", GEOM_OFF);
			who.solve();
			who.wait(0.1);
			ok &= check(who.holds({}), "a module that is off holds nothing");
			return ok;
		}
	}

	bool DroneTest::run()
	{
		bool ok = fromKeys();
		ok &= withPlaying();
		ok &= changes();
		return ok & stops();
	}
}
