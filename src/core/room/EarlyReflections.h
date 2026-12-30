// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/absorption/AbsorptionBank.h"
#include "core/engine/CoreConstants.hpp"
#include "core/room/DelayBuffer.h"
#include "core/room/GlidingTap.h"
#include "core/engine/QuietGate.h"
#include "core/engine/GlidingValue.h"
#include "models/room/RoomConfig.hpp"
#include "models/room/RoomArrivals.hpp"

namespace instrument
{
	// Every source's early reflections (EarlyReflectionDesign): one delay per spot holding what its source
	// radiates, read by each of its image sources and by the network's feed, which leaves when the direct sound
	// arrives. The reflections of one class are filtered together, once for every source: through the filter of
	// the surface they met first, then of the one they met last (shared with the single reflections from it).
	class EarlyReflections
	{
	public:
		// Allocates the delays (never on the audio thread).
		void prepare(double sampleRate);
		// Silences the reflections and sets their glides at this configuration, without allocating.
		void reset(const RoomConfig &config);
		// Sets their glides at this configuration: for reflections that hold nothing audible.
		void settle(const RoomConfig &config);
		// The losses of the surfaces and of the feed.
		void configure(const RoomConfig &config);
		// One sample: the reflections in l and r, and what the first `spots` sources feed the network.
		void process(const double (&source)[place::SPOTS], int spots, const RoomConfig &config, double &l, double &r, double &feed,
					 RoomArrivals arrivals = {});

	private:
		DelayBuffer delays[place::SPOTS];
		GlidingTap taps[place::SPOTS][ROOM_IMAGE_SOURCES];
		GlidingLength feedLength[place::SPOTS];
		QuietGate rest[place::SPOTS]; // a source that no longer sounds has no reflection left to follow
		void settle(int spot, const RoomConfig &config);

		static constexpr int TWICE_REFLECTED = REFLECTION_CLASS_COUNT - REFLECTION_WALL_WALL;
		static constexpr int FEED_PATH = 2 * ROOM_SURFACE_COUNT;
		AbsorptionBank<2 * TWICE_REFLECTED> before; // the first surface of each double reflection, left then right
		AbsorptionBank<FEED_PATH + 1> last;			// each surface, left then right, then the network's feed
		GlidingValue surfaceGain[ROOM_SURFACE_COUNT], lateGain;
	};
}
