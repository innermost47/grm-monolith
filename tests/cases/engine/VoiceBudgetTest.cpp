// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/VoiceBudgetTest.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr int LOWEST = 21, HIGHEST = 108;

		// Keys struck then lifted, one after the other, their pedal down.
		class Ringing
		{
		public:
			explicit Ringing(const std::string &preset, const std::vector<std::pair<std::string, float>> &changes = {}) : model(std::make_unique<Model>()), engine(std::make_unique<Engine>())
			{
				auto settings = ParameterRegistry::defaults();
				for (const auto &[id, value] : PresetSound::load(preset))
					if (settings.values.count(id))
						settings.values[id] = value;
				for (const auto &[id, value] : changes)
					settings.values.at(id) = value;
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				ready = NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && engine->updateModel(*model);
				engine->setSustainPedal(true);
			}

			void strike(int key, float force = 0.6f)
			{
				engine->noteOn(key, force);
				engine->noteOff(key);
				wait(2);
			}

			void wait(int blocks)
			{
				for (int b = 0; b < blocks; ++b)
					engine->render(buffer);
			}

			// Whether a key struck now takes the place of nobody, itself included: it still rings.
			bool rings(int key) const
			{
				for (int slot = 0; slot < VOICE_POOL_SIZE; ++slot)
					if (engine->shown().note(0, slot) == static_cast<float>(key))
						return true;
				return false;
			}

			// Of the time there is to compute it.
			double load()
			{
				constexpr int BLOCKS = 40;
				const auto start = std::chrono::steady_clock::now();
				wait(BLOCKS);
				return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() / (BLOCKS * RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE);
			}

			std::unique_ptr<Model> model;
			std::unique_ptr<Engine> engine;
			juce::AudioBuffer<float> buffer{RENDER_CHANNELS, RENDER_BLOCK_SIZE};
			bool ready = false;
		};

		bool check(bool condition, const char *what)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
			return condition;
		}
	}

	bool VoiceBudgetTest::run()
	{
		juce::ScopedNoDenormals noDenormals;
		bool ok = true;
		{
			Ringing bells("Manjira");
			for (int k = 0; k < 40; ++k)
				bells.strike(48 + k);
			std::printf("    %d cymbals ring, %.0f %% of the time\n", bells.engine->soundingNotes(), 100.0 * bells.load());
			ok &= check(bells.ready && bells.engine->soundingNotes() == 40, "light notes all ring to their end");
		}
		{
			// The whole keyboard under the pedal: its first note was struck hard, and lasts.
			Ringing piano("Piano", {{ROOM_KEY_ID, 1.0f}});
			piano.strike(28, 1.0f);
			for (int key = LOWEST + 24; key <= HIGHEST; ++key)
				piano.strike(key, 0.4f);
			const int notes = piano.engine->soundingNotes(), work = piano.engine->ringingWork();
			std::printf("    %d strings ring, %d modes a sample, %.0f %% of the time\n", notes, work, 100.0 * piano.load());
			ok &= check(work <= VOICE_WORK + BANK_MODE_CAPACITY && notes > 2 * MAX_VOICES, "a whole keyboard stays within the time there is");
			ok &= check(piano.rings(28) && piano.rings(HIGHEST), "the loudest stays, however old, and so does the last one");
		}
		{
			Ringing piano("Piano");
			piano.engine->ease(1.0);
			for (int key = 60; key < 60 + 3 * MAX_VOICES; ++key)
				piano.strike(key);
			const int late = piano.engine->soundingNotes();
			piano.engine->ease(0.0);
			for (int key = 60; key < 60 + 3 * MAX_VOICES; ++key)
				piano.strike(key);
			std::printf("    %d strings on a machine that is late, %d on one that is not\n", late, piano.engine->soundingNotes());
			ok &= check(late >= MAX_VOICES && late < piano.engine->soundingNotes(), "a machine that is late keeps fewer notes, never less than eight");
		}
		{
			// A piano beside bells: one string a key, whoever plays with it.
			Ringing both("Piano", {{"m2_geom", static_cast<float>(GEOM_BELL)}, {"m2_keyboard", 1.0f}, {"m2_keytrack", 1.0f}, {"coup_1_2", 0.0f}});
			for (int k = 0; k < 5; ++k)
				both.strike(60);
			int strings = 0, bells = 0;
			for (int slot = 0; slot < VOICE_POOL_SIZE; ++slot)
			{
				strings += both.engine->sounds(slot, 0);
				bells += both.engine->sounds(slot, 1);
			}
			std::printf("    five strokes of one key: %d string, %d bells\n", strings, bells);
			ok &= check(strings == 1 && bells == 5, "a key struck again strikes the string it has");
		}
		return ok;
	}
}
