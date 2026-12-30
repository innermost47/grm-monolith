// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomAcoustics.h"
#include <algorithm>
#include <cmath>
#include "core/room/absorption/AirAbsorption.h"

namespace instrument
{
	RoomAcoustics::RoomAcoustics(const RoomGeometry &geometry, const BandAbsorption &absorption) : geom(geometry)
	{
		std::copy(absorption, absorption + ROOM_BANDS, alpha);
	}

	double RoomAcoustics::wallAbsorption(double frequency) const
	{
		if (frequency <= ROOM_BAND_CENTRES_HZ[0])
			return alpha[0];
		for (int b = 1; b < ROOM_BANDS; ++b)
		{
			if (frequency <= ROOM_BAND_CENTRES_HZ[b])
			{
				const double t = std::log(frequency / ROOM_BAND_CENTRES_HZ[b - 1]) / std::log(ROOM_BAND_CENTRES_HZ[b] / ROOM_BAND_CENTRES_HZ[b - 1]);
				return alpha[b - 1] + t * (alpha[b] - alpha[b - 1]);
			}
		}
		return alpha[ROOM_BANDS - 1];
	}

	double RoomAcoustics::reverbTime(double frequency) const
	{
		return geom.sabineReverbTime(wallAbsorption(frequency), AirAbsorption::intensityCoefficient(frequency));
	}

	double RoomAcoustics::criticalDistance(double frequency) const
	{
		return geom.criticalDistance(reverbTime(frequency));
	}
}
