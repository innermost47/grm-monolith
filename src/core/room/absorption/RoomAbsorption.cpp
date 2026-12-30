// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/absorption/RoomAbsorption.h"
#include <algorithm>
#include "core/room/absorption/SurfaceMaterialLibrary.h"

namespace instrument
{
	void RoomAbsorption::surfaces(const RoomFinish &finish, SurfaceAbsorption &out)
	{
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			SurfaceMaterialLibrary::bandAbsorption(finish.material[s], out[s]);
		BandAbsorption furnishingAlpha;
		SurfaceMaterialLibrary::bandAbsorption(SurfaceMaterialLibrary::furnishing(), furnishingAlpha);

		const double share = std::clamp(finish.furnishedShare, ROOM_FURNISHING_MIN, ROOM_FURNISHING_MAX);
		for (int b = 0; b < ROOM_BANDS; ++b)
			out[ROOM_SURFACE_FLOOR][b] += share * (furnishingAlpha[b] - out[ROOM_SURFACE_FLOOR][b]);
	}

	void RoomAbsorption::mean(const RoomGeometry &geometry, const SurfaceAbsorption &surfaceAlpha, BandAbsorption &out)
	{
		for (int b = 0; b < ROOM_BANDS; ++b)
		{
			double area = 0.0;
			for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
				area += geometry.surfaceArea(static_cast<RoomSurface>(s)) * surfaceAlpha[s][b];
			out[b] = area / geometry.surface();
		}
	}

	void RoomAbsorption::mean(const RoomGeometry &geometry, const RoomFinish &finish, BandAbsorption &out)
	{
		SurfaceAbsorption surfaceAlpha;
		surfaces(finish, surfaceAlpha);
		mean(geometry, surfaceAlpha, out);
	}
}
