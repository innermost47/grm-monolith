// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/DirectPathDesign.h"
#include <algorithm>
#include <cmath>
#include "core/RoomLossDesign.h"

namespace instrument
{
	double DirectPathDesign::distance(const RoomGeometry &geometry, double askedDistance, double pan)
	{
		const double azimuth = std::clamp(pan, -1.0, 1.0) * ROOM_PAN_AZIMUTH_DEGREES * PI / 180.0;
		return std::clamp(askedDistance, ROOM_SOURCE_DISTANCE_MIN, geometry.sourceDistanceLimit(azimuth));
	}

	void DirectPathDesign::design(const RoomGeometry &geometry, const double (&askedDistances)[NUM_MODULES], const double (&pans)[NUM_MODULES],
								  double sampleRate, RoomConfig &room)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const double r = distance(geometry, askedDistances[m], pans[m]);
			room.direct_len[m] = r / SPEED_OF_SOUND * sampleRate;
			room.direct_gain[m] = 1.0 / r;
			RoomLossDesign::designAirPath(static_cast<int>(std::lround(room.direct_len[m])), sampleRate, room.direct_loss[m]);
		}
	}

	int DirectPathDesign::capacity(double sampleRate)
	{
		return static_cast<int>(std::ceil(ROOM_SOURCE_DISTANCE_MAX / SPEED_OF_SOUND * sampleRate)) + 1;
	}
}
