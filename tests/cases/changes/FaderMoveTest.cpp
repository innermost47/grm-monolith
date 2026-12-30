// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/FaderMoveTest.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Clock = std::chrono::steady_clock;
		constexpr int BLOCK = 256;
		constexpr double SECONDS = 4.0;
		constexpr float LEVEL = 0.35f;

		// One module of a preset, put in the place of another.
		void seat(Settings &settings, const std::string &preset, int from, int to)
		{
			const auto source = ParameterRegistry::modulePrefix(from), target = ParameterRegistry::modulePrefix(to);
			for (const auto &[id, value] : PresetSound::load(preset))
				if (id.rfind(source, 0) == 0)
					settings.values[target + id.substr(source.size())] = value;
		}

		Settings band()
		{
			auto settings = ParameterRegistry::defaults();
			seat(settings, "Didgeridoo", 0, 0);
			seat(settings, "Sitar", 0, 1);
			seat(settings, "Darbouka", 0, 2);
			seat(settings, "Sitar and Tabla", 1, 3);
			settings.values["m4_tanpura_auto"] = 1.0f;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				settings.values[ParameterRegistry::modulePrefix(m) + "sequencer"] = 1.0f;
				settings.values[ParameterRegistry::modulePrefix(m) + "out_mix"] = LEVEL;
			}
			settings.values["coup_1_2"] = 0.5f;
			return settings;
		}

		// How a fader that moves reaches the engine: not at all (the same model again), with a whole model, or alone.
		enum class Way { None, Same, Model, Alone };
		struct Take
		{
			std::vector<float> wave;
			double load = 0.0, worst = 0.0; // of the time the sound lasts; the longest a model takes, ms
		};

		Take play(Way way)
		{
			auto settings = band();
			auto model = std::make_unique<Model>();
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, BLOCK);
			engine->updateModel(*model);
			juce::AudioBuffer<float> buffer(2, BLOCK);
			juce::ScopedNoDenormals none;
			TransportState transport;
			transport.playing = true;
			transport.bpm = 120.0;
			const int blocks = static_cast<int>(SECONDS * DEFAULT_SAMPLE_RATE / BLOCK);
			Take take;
			RoomDesignCache rooms;
			for (int b = 0; b < blocks; ++b)
			{
				if (way != Way::None && b > blocks / 4 && b % 4 == 0)
				{
					MixLevels levels;
					for (int m = 0; m < NUM_MODULES; ++m)
						levels.places[m] = LEVEL;
					if (way != Way::Same)
						settings.values["m4_out_mix"] = LEVEL + 0.3f * static_cast<float>(b - blocks / 4) / static_cast<float>(blocks);
					levels.places[3] = settings.values["m4_out_mix"];
					if (way != Way::Alone)
						NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model, &rooms);
					const auto start = Clock::now();
					if (way == Way::Alone)
						engine->setLevels(levels);
					else
						engine->updateModel(*model);
					take.worst = std::max(take.worst, 1000.0 * std::chrono::duration<double>(Clock::now() - start).count());
				}
				buffer.clear();
				transport.ppq = b * BLOCK * 2.0 / DEFAULT_SAMPLE_RATE;
				const auto began = Clock::now();
				engine->beginBlock(transport);
				if (b == 0)
				{
					engine->triggerSequencerModule(0, 36, 0.8f);
					engine->triggerSequencerModule(1, 48, 0.8f);
				}
				if (b % 90 == 0)
					engine->triggerSequencerModule(2, 48, 0.8f);
				engine->renderRange(buffer, 0, BLOCK);
				engine->endBlock();
				take.load += std::chrono::duration<double>(Clock::now() - began).count() / SECONDS;
				take.wave.insert(take.wave.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
			}
			return take;
		}

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}
	}

	bool FaderMoveTest::run()
	{
		if (std::getenv("GRM_BAND") != nullptr) // for a profiler
		{
			for (int i = 0; i < 8; ++i)
				play(Way::None);
			return true;
		}
		const auto still = play(Way::None), same = play(Way::Same), solved = play(Way::Model), alone = play(Way::Alone);
		std::printf("    the band takes %.0f %% of the time it plays; a model %.2f ms at worst, a fader %.4f ms\n", 100.0 * still.load, solved.worst, alone.worst);
		bool ok = expect(same.wave == still.wave, "a model that brings nothing new changes nothing");
		ok &= expect(solved.wave != still.wave, "a fader that moves is heard");
		ok &= expect(alone.wave == solved.wave, "it sounds the same without a new model");
		auto settings = band();
		const float before = mixer::levelOf(settings, "m2_");
		settings.values["m2_gain"] = 6.0f;
		ok &= expect(std::abs(mixer::levelOf(settings, "m2_") / before - 1.9953f) < 1e-3f && mixer::isLevel("m2_gain") && !mixer::isLevel("m2_size"), "the gain of a module goes with its fader");
		ok &= expect(still.load < 1.0, "four instruments at once are played in time");
		return ok;
	}
}
