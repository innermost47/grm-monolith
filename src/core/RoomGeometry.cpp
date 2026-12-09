// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/RoomGeometry.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "core/Primes.h"

namespace instrument
{
	RoomGeometry::RoomGeometry(double w)
		: width(w), depth(ROOM_DEPTH_RATIO * w), height(std::max(ROOM_MIN_HEIGHT, ROOM_HEIGHT_RATIO * w))
	{
	}

	double RoomGeometry::surfaceArea(RoomSurface surface) const
	{
		return surface == ROOM_SURFACE_WALLS ? 2.0 * (width + depth) * height : width * depth;
	}

	double RoomGeometry::sourceDistanceLimit(double azimuth) const
	{
		const double across = std::abs(std::sin(azimuth)), ahead = std::cos(azimuth);
		double wall = std::numeric_limits<double>::max();
		if (across > 0.0)
			wall = std::min(wall, 0.5 * width / across);
		if (ahead > 0.0)
			wall = std::min(wall, (1.0 - ROOM_LISTENER_DEPTH_SHARE) * depth / ahead);
		else if (ahead < 0.0)
			wall = std::min(wall, ROOM_LISTENER_DEPTH_SHARE * depth / -ahead);
		return std::max(ROOM_SOURCE_DISTANCE_MIN, wall - ROOM_SOURCE_WALL_CLEARANCE);
	}

	double RoomGeometry::sabineReverbTime(double meanAbsorption, double airIntensityCoefficient) const
	{
		return SABINE_CONSTANT * volume() / (surface() * meanAbsorption + 4.0 * airIntensityCoefficient * volume());
	}

	double RoomGeometry::criticalDistance(double reverbTime) const
	{
		return ROOM_CRITICAL_DISTANCE_CONSTANT * std::sqrt(volume() / reverbTime);
	}

	void RoomGeometry::lineLengths(double sampleRate, int (&lengths)[ROOM_LINES]) const
	{
		double ratios[ROOM_LINES];
		double meanRatio = 0.0;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			ratios[i] = std::pow(ROOM_LINE_SPAN, static_cast<double>(i) / (ROOM_LINES - 1));
			meanRatio += ratios[i] / ROOM_LINES;
		}
		const double meanLength = meanFreePath() / SPEED_OF_SOUND * sampleRate;
		int previous = 1;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			const int target = static_cast<int>(std::lround(meanLength * ratios[i] / meanRatio));
			lengths[i] = Primes::next(std::max(target, previous + 1));
			previous = lengths[i];
		}
	}

	int RoomGeometry::longestLine(double sampleRate)
	{
		int lengths[ROOM_LINES];
		RoomGeometry(ROOM_SIZE_MAX).lineLengths(sampleRate, lengths);
		return lengths[ROOM_LINES - 1];
	}
}
