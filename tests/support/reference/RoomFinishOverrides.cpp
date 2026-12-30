// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/reference/RoomFinishOverrides.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/absorption/SurfaceMaterialLibrary.h"

namespace grmtest
{
	void RoomFinishOverrides::append(Overrides &out, int walls, int floor, int ceiling, double furnishedShare)
	{
		using instrument::RoomSurface;
		using instrument::SurfaceMaterialLibrary;
		const int materials[instrument::ROOM_SURFACE_COUNT] = {walls, floor, ceiling};
		for (int s = 0; s < instrument::ROOM_SURFACE_COUNT; ++s)
		{
			const auto surface = static_cast<RoomSurface>(s);
			out.push_back({instrument::ParameterRegistry::roomSurfaceId(surface), static_cast<float>(SurfaceMaterialLibrary::choiceOf(surface, materials[s]))});
		}
		out.push_back({"coup_furnish", static_cast<float>(furnishedShare)});
	}

	void RoomFinishOverrides::appendDeadest(Overrides &out)
	{
		append(out, instrument::SURFACE_ABSORBER_PANELS, instrument::SURFACE_CARPET, instrument::SURFACE_CEILING_ABSORBER, instrument::ROOM_FURNISHING_MAX);
	}
}
