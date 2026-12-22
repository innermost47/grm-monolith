// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/RealtimeAllocationTest.h"
#include <cstdio>
#include <memory>
#include <string>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/TripleBuffer.hpp"
#include "models/ExciterType.hpp"
#include "models/LfoTarget.hpp"
#include "support/AllocationTracker.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr int LFO_TARGET_COUNT = instrument::LFO_TARGET_COUNT - 1; // every target but None
		constexpr int BLOCKS_PER_PHASE = 64;

		// All four modules on, every module LFO active with a different target and wave.
		instrument::Settings modulatedRack(int targetOffset)
		{
			auto s = instrument::ParameterRegistry::defaults();
			for (int m = 1; m <= instrument::NUM_MODULES; ++m)
			{
				const std::string p = "m" + std::to_string(m) + "_";
				const int target = 1 + (m - 1 + targetOffset) % LFO_TARGET_COUNT;
				s.values[p + "geom"] = static_cast<float>(m);
				s.values[p + "out_mix"] = 0.5f;
				for (int slot = 0; slot < instrument::LFOS_PER_MODULE; ++slot)
				{
					const auto prefix = instrument::ParameterRegistry::lfoPrefix(p, slot);
					s.values[prefix + "lfo_target"] = static_cast<float>(1 + (target - 1 + slot) % LFO_TARGET_COUNT);
					s.values[prefix + "lfo_wave"] = static_cast<float>((target + slot) % instrument::LFO_WAVE_COUNT);
					s.values[prefix + "lfo_rate"] = 7.0f;
					s.values[prefix + "lfo_depth"] = 0.8f;
				}
			}
			s.values["coup_2_3"] = 0.3f;
			s.values["coup_3_4"] = 0.3f;
			return s;
		}
	}

	bool RealtimeAllocationTest::run()
	{
		// Everything below this line until begin() is setup that legitimately allocates.
		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);

		auto exchange = std::make_unique<instrument::TripleBuffer<instrument::Model>>();
		instrument::Model initial;
		instrument::NetworkSolver::solve(modulatedRack(0), DEFAULT_SAMPLE_RATE, initial);
		engine->updateModel(initial);

		juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		std::size_t total = 0;
		bool ok = true;

		auto renderBlocks = [&](int count)
		{
			for (int b = 0; b < count; ++b)
			{
				buffer.clear();
				engine->render(buffer);
			}
		};

		auto check = [&](const char *phase, std::size_t count)
		{
			std::printf("[%s] %-48s %zu allocation(s)\n", count == 0 ? "PASS" : "FAIL", phase, count);
			total += count;
			ok &= count == 0;
		};

		AllocationTracker::begin();
		for (int n = 0; n < instrument::MAX_VOICES + 2; ++n)
			engine->noteOn(48 + n * 3, 0.9f);
		renderBlocks(BLOCKS_PER_PHASE);
		check("notes (with voice stealing) + modulated render", AllocationTracker::end());

		for (int e = 0; e < instrument::EXCITER_TYPE_COUNT; ++e)
		{
			auto settings = modulatedRack(0);
			settings.values[instrument::ROOM_KEY_ID] = static_cast<float>(e % 2);
			for (int m = 1; m <= instrument::NUM_MODULES; ++m)
				settings.values["m" + std::to_string(m) + "_exciter"] = static_cast<float>(e);
			if (e == instrument::ExciterLips)
			{
				settings.values["m1_geom"] = static_cast<float>(instrument::GEOM_CLOSED_TUBE);
				settings.values["m1_lip_didj"] = 1.0f;
				settings.values["m1_lip_phonation"] = 1.0f;
				settings.values["m1_lip_call"] = 1.0f;
			}
			instrument::Model withExciter;
			instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, withExciter);

			AllocationTracker::begin();
			engine->updateModel(withExciter);
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				engine->triggerSequencerModule(m, 60 + e, 0.8f);
			renderBlocks(BLOCKS_PER_PHASE / 4);
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
				engine->releaseSequencerModule(m);
			renderBlocks(BLOCKS_PER_PHASE / 8);
			const std::size_t count = AllocationTracker::end();
			check(("sequencer trigger/release, exciter " + std::to_string(e)).c_str(), count);
		}

		for (int offset = 1; offset < LFO_TARGET_COUNT; offset += 3)
		{
			instrument::NetworkSolver::solve(modulatedRack(offset), DEFAULT_SAMPLE_RATE, exchange->writeSlot());
			exchange->publish();

			AllocationTracker::begin();
			if (const auto *model = exchange->consume())
				engine->updateModel(*model);
			renderBlocks(BLOCKS_PER_PHASE / 2);
			const std::size_t count = AllocationTracker::end();
			check(("model exchange + update, LFO target offset " + std::to_string(offset)).c_str(), count);
		}

		AllocationTracker::begin();
		for (int n = 0; n < instrument::MAX_VOICES + 2; ++n)
			engine->noteOff(48 + n * 3);
		renderBlocks(BLOCKS_PER_PHASE);
		check("note offs + release render", AllocationTracker::end());

		std::printf("total allocations on the audio path: %zu\n", total);
		return ok;
	}
}
