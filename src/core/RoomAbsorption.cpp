// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/RoomAbsorption.h"
#include <algorithm>
#include "core/SurfaceMaterialLibrary.h"

namespace instrument
{
	void RoomAbsorption::mean(const RoomGeometry &geometry, const RoomFinish &finish, BandAbsorption &out)
	{
		BandAbsorption surfaceAlpha[ROOM_SURFACE_COUNT];
		BandAbsorption furnishingAlpha;
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			SurfaceMaterialLibrary::bandAbsorption(finish.material[s], surfaceAlpha[s]);
		SurfaceMaterialLibrary::bandAbsorption(SurfaceMaterialLibrary::furnishing(), furnishingAlpha);

		const double share = std::clamp(finish.furnishedShare, ROOM_FURNISHING_MIN, ROOM_FURNISHING_MAX);
		const double furnished = share * geometry.surfaceArea(ROOM_SURFACE_FLOOR);
		for (int b = 0; b < ROOM_BANDS; ++b)
		{
			double area = furnished * (furnishingAlpha[b] - surfaceAlpha[ROOM_SURFACE_FLOOR][b]);
			for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
				area += geometry.surfaceArea(static_cast<RoomSurface>(s)) * surfaceAlpha[s][b];
			out[b] = area / geometry.surface();
		}
	}
}
