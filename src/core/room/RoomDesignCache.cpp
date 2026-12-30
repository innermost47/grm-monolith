// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomDesignCache.h"
#include "core/room/EarlyReflectionDesign.h"
#include "core/room/absorption/RoomAbsorption.h"
#include "core/room/RoomAcoustics.h"
#include "core/room/RoomGeometry.h"
#include "core/room/RoomNetworkDesign.h"

namespace instrument
{
	const RoomConfig &RoomDesignCache::design(double size, const RoomFinish &finish, double sampleRate)
	{
		if (holds(size, finish, sampleRate))
			return room;
		valid = false; // until the new design is whole

		// Shoebox room derived from its width, its surfaces' materials and its furnishing: a reverberation time per
		// octave band (Sabine, the surfaces' absorption and the air's), then the network that reproduces it.
		const RoomGeometry geometry(size);
		RoomAbsorption::SurfaceAbsorption surfaceAlpha;
		RoomAbsorption::surfaces(finish, surfaceAlpha);
		BandAbsorption absorption;
		RoomAbsorption::mean(geometry, surfaceAlpha, absorption);
		const RoomAcoustics acoustics(geometry, absorption);
		room = RoomConfig{};
		RoomNetworkDesign::design(acoustics, sampleRate, room);
		EarlyReflectionDesign::designSurfaces(acoustics, surfaceAlpha, sampleRate, room);

		valid = true;
		designedSize = size;
		designedRate = sampleRate;
		designedFinish = finish;
		return room;
	}

	bool RoomDesignCache::holds(double size, const RoomFinish &finish, double sampleRate) const
	{
		if (!valid || size != designedSize || sampleRate != designedRate || finish.furnishedShare != designedFinish.furnishedShare)
			return false;
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
		{
			if (finish.material[s] != designedFinish.material[s])
				return false;
		}
		return true;
	}
}
