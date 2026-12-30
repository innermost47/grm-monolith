// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/DirectPathDesign.h"
#include <algorithm>
#include <cmath>
#include "core/room/RoomLossDesign.h"

namespace instrument
{
	double DirectPathDesign::azimuth(double pan)
	{
		return std::clamp(pan, -1.0, 1.0) * ROOM_PAN_AZIMUTH_DEGREES * PI / 180.0;
	}

	double DirectPathDesign::pan(double azimuth)
	{
		return std::asin(std::sin(azimuth)) * 180.0 / (PI * ROOM_PAN_AZIMUTH_DEGREES);
	}

	double DirectPathDesign::distance(const RoomGeometry &geometry, double askedDistance, double pan)
	{
		return std::clamp(askedDistance, ROOM_SOURCE_DISTANCE_MIN, geometry.sourceDistanceLimit(azimuth(pan)));
	}

	void DirectPathDesign::design(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomConfig &room)
	{
		room.spots = stands.count;
		for (int m = 0; m < stands.count; ++m)
		{
			const auto &stand = stands.at[static_cast<std::size_t>(m)];
			const double r = distance(geometry, stand.distance, stand.pan);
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
