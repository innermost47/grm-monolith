// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/EarlyReflections.h"
#include <algorithm>
#include "core/EarlyReflectionDesign.h"

namespace instrument
{
	void EarlyReflections::prepare(double sampleRate)
	{
		const int capacity = EarlyReflectionDesign::capacity(sampleRate);
		for (auto &delay : delays)
			delay.prepare(capacity);
	}

	void EarlyReflections::reset(const RoomConfig &config)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			delays[m].clear();
		lateFilter.reset();
		for (int c = 0; c < REFLECTION_CLASS_COUNT; ++c)
		{
			beforeLeft[c].reset();
			beforeRight[c].reset();
		}
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
		{
			surfaceLeft[s].reset();
			surfaceRight[s].reset();
		}
		settle(config);
	}

	void EarlyReflections::settle(const RoomConfig &config)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
				taps[m][i].reset(config.images[m][i]);
			feedLength[m].snap(config.direct_len[m]);
		}
		lateGain.snap(config.late_loss.gain);
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			surfaceGain[s].snap(config.surface_loss[s].gain);
	}

	void EarlyReflections::process(const double (&source)[NUM_MODULES], const RoomConfig &config, double &l, double &r, double &feed,
								   RoomArrivals arrivals)
	{
		auto &left = arrivals.left, &right = arrivals.right;
		double arrived = arrivals.feed;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			DelayBuffer &delay = delays[m];
			for (int i = 0; i < ROOM_IMAGE_SOURCES; ++i)
				taps[m][i].accumulate(delay, config.images[m][i], left, right);
			const double arrival = feedLength[m].toward(std::clamp(config.direct_len[m], 1.0, delay.longest()), ROOM_LINE_LENGTH_SMOOTHING);
			arrived += delay.read(arrival);
			delay.write(source[m]);
		}

		const LineLoss &late = config.late_loss;
		feed = ROOM_LATE_FEED_GAIN * lateGain.toward(late.gain, ROOM_LOSS_SMOOTHING) * lateFilter.process(arrived, late.pole, late.eq);

		double gain[ROOM_SURFACE_COUNT];
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			gain[s] = surfaceGain[s].toward(config.surface_loss[s].gain, ROOM_LOSS_SMOOTHING);

		double reachedLeft[ROOM_SURFACE_COUNT] = {}, reachedRight[ROOM_SURFACE_COUNT] = {};
		for (int c = 0; c < REFLECTION_CLASS_COUNT; ++c)
		{
			const ReflectionSurfaces &met = REFLECTION_SURFACES[c];
			if (met.before == ROOM_SURFACE_COUNT)
			{
				reachedLeft[met.last] += left[c];
				reachedRight[met.last] += right[c];
				continue;
			}
			const LineLoss &first = config.surface_loss[met.before];
			reachedLeft[met.last] += gain[met.before] * beforeLeft[c].process(left[c], first.pole, first.eq);
			reachedRight[met.last] += gain[met.before] * beforeRight[c].process(right[c], first.pole, first.eq);
		}

		l = r = 0.0;
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
		{
			const LineLoss &loss = config.surface_loss[s];
			l += gain[s] * surfaceLeft[s].process(reachedLeft[s], loss.pole, loss.eq);
			r += gain[s] * surfaceRight[s].process(reachedRight[s], loss.pole, loss.eq);
		}
	}
}
