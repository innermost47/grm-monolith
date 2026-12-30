// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/room/BandAbsorption.hpp"
#include "models/room/RoomSurface.hpp"
#include "models/room/SurfaceMaterial.hpp"
#include "models/room/SurfaceMaterialId.hpp"

namespace instrument
{
	// Published absorption coefficients of the materials a room is built from (sources in SurfaceMaterialLibrary.cpp),
	// and which of them each surface offers.
	class SurfaceMaterialLibrary
	{
	public:
		static const SurfaceMaterial &get(int materialId);
		// The material of a surface's choice parameter (choice index in that surface's list).
		static int materialOf(RoomSurface surface, int choice);
		// The choice index of a material on a surface, -1 if the surface does not offer it.
		static int choiceOf(RoomSurface surface, int materialId);
		static int choiceCount(RoomSurface surface);
		static int defaultChoice(RoomSurface surface);
		static std::vector<std::string> names(RoomSurface surface);
		// What the furnishing (coup_furnish) is made of.
		static int furnishing() { return SURFACE_UPHOLSTERED_SEATS; }
		// A material's absorption in every room band: measured bands as published, the nearest one held beyond them.
		static void bandAbsorption(int materialId, BandAbsorption &out);
	};
}
