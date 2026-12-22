// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/AbsorptionFilter.h"
#include "core/CoreConstants.hpp"
#include "core/DelayBuffer.h"
#include "core/GlidingTap.h"
#include "core/GlidingValue.h"
#include "models/RoomConfig.hpp"
#include "models/RoomArrivals.hpp"

namespace instrument
{
	// Every module's early reflections (EarlyReflectionDesign): one delay per module holding what its source
	// radiates, read by each of its image sources and by the network's feed, which leaves when the direct sound
	// arrives. The reflections of one class are filtered together, once for every module: through the filter of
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
		// One sample: the reflections in l and r, and what the modules feed the network.
		void process(const double (&source)[NUM_MODULES], const RoomConfig &config, double &l, double &r, double &feed,
					 RoomArrivals arrivals = {});

	private:
		DelayBuffer delays[NUM_MODULES];
		GlidingTap taps[NUM_MODULES][ROOM_IMAGE_SOURCES];
		GlidingValue feedLength[NUM_MODULES];
		AbsorptionFilter lateFilter;
		GlidingValue lateGain;
		AbsorptionFilter beforeLeft[REFLECTION_CLASS_COUNT], beforeRight[REFLECTION_CLASS_COUNT];
		AbsorptionFilter surfaceLeft[ROOM_SURFACE_COUNT], surfaceRight[ROOM_SURFACE_COUNT];
		GlidingValue surfaceGain[ROOM_SURFACE_COUNT];
	};
}
