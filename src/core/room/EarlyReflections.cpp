// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/EarlyReflections.h"
#include <algorithm>
#include <cmath>
#include "core/room/EarlyReflectionDesign.h"

namespace instrument
{
	void EarlyReflections::prepare(double sampleRate)
	{
		const int capacity = EarlyReflectionDesign::capacity(sampleRate);
		for (int m = 0; m < place::SPOTS; ++m)
		{
			delays[m].prepare(capacity);
			rest[m].prepare(sampleRate, ROOM_REST_SECONDS);
		}
	}

	void EarlyReflections::reset(const RoomConfig &config)
	{
		for (int m = 0; m < place::SPOTS; ++m)
		{
			delays[m].clear();
			rest[m].rest();
		}
		before.reset();
		last.reset();
		settle(config);
	}

	void EarlyReflections::settle(int spot, const RoomConfig &config)
	{
		for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
			taps[spot][i].reset(config.images[spot][i]);
		feedLength[spot].snap(config.direct_len[spot]);
	}

	void EarlyReflections::settle(const RoomConfig &config)
	{
		for (int m = 0; m < place::SPOTS; ++m)
			settle(m, config);
		lateGain.snap(config.late_loss.gain);
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			surfaceGain[s].snap(config.surface_loss[s].gain);
		before.settle();
		last.settle();
	}

	void EarlyReflections::configure(const RoomConfig &config)
	{
		for (int side = 0; side < 2; ++side)
		{
			for (int i = 0; i < TWICE_REFLECTED; ++i)
				before.configure(2 * i + side, config.surface_loss[REFLECTION_SURFACES[REFLECTION_WALL_WALL + i].before]);
			for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
				last.configure(2 * s + side, config.surface_loss[s]);
		}
		last.configure(FEED_PATH, config.late_loss);
	}

	void EarlyReflections::process(const double (&source)[place::SPOTS], int spots, const RoomConfig &config, double &l, double &r, double &feed,
								   RoomArrivals arrivals)
	{
		auto &left = arrivals.left, &right = arrivals.right;
		double arrived = arrivals.feed;
		for (int m = 0; m < spots; ++m)
		{
			if (rest[m].resting())
			{
				if (std::abs(source[m]) < ROOM_REST_LEVEL)
					continue;
				settle(m, config); // the room may have changed while it rested
			}
			rest[m].observe(source[m], ROOM_REST_LEVEL);
			DelayBuffer &delay = delays[m];
			for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
				taps[m][i].accumulate(delay, config.images[m][i], left, right);
			const double arrival = feedLength[m].toward(std::clamp(config.direct_len[m], 1.0, delay.longest()));
			arrived += delay.read(arrival);
			delay.write(source[m]);
		}

		double gain[ROOM_SURFACE_COUNT];
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			gain[s] = surfaceGain[s].toward(config.surface_loss[s].gain, ROOM_LOSS_SMOOTHING);

		double twice[2 * TWICE_REFLECTED];
		for (int i = 0; i < TWICE_REFLECTED; ++i)
		{
			twice[2 * i] = left[REFLECTION_WALL_WALL + i];
			twice[2 * i + 1] = right[REFLECTION_WALL_WALL + i];
		}
		before.process(twice);

		double reached[FEED_PATH + 1] = {};
		for (int c = 0; c < REFLECTION_WALL_WALL; ++c)
		{
			reached[2 * REFLECTION_SURFACES[c].last] += left[c];
			reached[2 * REFLECTION_SURFACES[c].last + 1] += right[c];
		}
		for (int i = 0; i < TWICE_REFLECTED; ++i)
		{
			const ReflectionSurfaces &met = REFLECTION_SURFACES[REFLECTION_WALL_WALL + i];
			reached[2 * met.last] += gain[met.before] * twice[2 * i];
			reached[2 * met.last + 1] += gain[met.before] * twice[2 * i + 1];
		}
		reached[FEED_PATH] = arrived;
		last.process(reached);

		l = r = 0.0;
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
		{
			l += gain[s] * reached[2 * s];
			r += gain[s] * reached[2 * s + 1];
		}
		feed = ROOM_LATE_FEED_GAIN * lateGain.toward(config.late_loss.gain, ROOM_LOSS_SMOOTHING) * reached[FEED_PATH];
	}
}
