// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomDesignCacheTest.h"
#include <chrono>
#include <cstdio>
#include <string>
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/RoomDesignCache.h"
#include "support/measure/RoomComparison.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double OTHER_SAMPLE_RATE = 96000.0;
		// The room's own design is most of a solve (measured on 09/12/2026: 35 of 45 ms): a module's change must
		// cost less than half a solve that designs the room.
		constexpr double MAX_CACHED_SHARE = 0.5;

		struct Change
		{
			const char *label;
			std::string id;
			float value;
			double sampleRate;
		};

		double solveSeconds(const instrument::Settings &settings, double sampleRate, instrument::Model &model, instrument::RoomDesignCache *cache)
		{
			const auto start = std::chrono::steady_clock::now();
			instrument::NetworkSolver::solve(settings, sampleRate, model, cache);
			return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		}
	}

	bool RoomDesignCacheTest::run()
	{
		auto settings = instrument::ParameterRegistry::defaults();
		instrument::RoomDesignCache cache;
		instrument::Model cached, fresh;
		bool ok = true;
		const double coldSeconds = solveSeconds(settings, DEFAULT_SAMPLE_RATE, cached, &cache);
		settings.values[instrument::ParameterRegistry::modulePrefix(0) + "distance"] = 1.0f;
		const double warmSeconds = solveSeconds(settings, DEFAULT_SAMPLE_RATE, cached, &cache);
		const bool fast = warmSeconds < MAX_CACHED_SHARE * coldSeconds;
		ok &= fast;
		std::printf("    [%s] a module moved: solved in %.1f ms, %.1f ms with the room designed (need < %.0f %%)\n", fast ? "ok" : "FAIL",
					1000.0 * warmSeconds, 1000.0 * coldSeconds, 100.0 * MAX_CACHED_SHARE);

		const Change changes[] = {
			{"a module's distance", instrument::ParameterRegistry::modulePrefix(0) + "distance", 3.0f, DEFAULT_SAMPLE_RATE},
			{"a module's pan", instrument::ParameterRegistry::modulePrefix(1) + "pan", -0.5f, DEFAULT_SAMPLE_RATE},
			{"the room's size", "coup_room", 20.0f, DEFAULT_SAMPLE_RATE},
			{"the floor's material", instrument::ParameterRegistry::roomSurfaceId(instrument::ROOM_SURFACE_FLOOR), 0.0f, DEFAULT_SAMPLE_RATE},
			{"the furnishing", "coup_furnish", 0.8f, DEFAULT_SAMPLE_RATE},
			{"the sample rate", "coup_furnish", 0.8f, OTHER_SAMPLE_RATE},
		};
		for (const auto &change : changes)
		{
			settings.values[change.id] = change.value;
			solveSeconds(settings, change.sampleRate, cached, &cache);
			solveSeconds(settings, change.sampleRate, fresh, nullptr);
			const bool same = RoomComparison::same(cached.room, fresh.room);
			ok &= same;
			std::printf("    [%s] after %s: the cached room is the one designed afresh\n", same ? "ok" : "FAIL", change.label);
		}
		return ok;
	}
}
