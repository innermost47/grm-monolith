// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/room/absorption/RoomAbsorption.h"
#include "core/room/RoomAcoustics.h"
#include "models/room/RoomConfig.hpp"
#include "models/room/RoomStands.hpp"

namespace instrument
{
	// Each module's early reflections: the image sources of the rectangular room up to ROOM_REFLECTION_ORDER (Allen &
	// Berkley 1979), each arriving after its path, spread in 1/r through the air along it (ISO 9613-1), heard from
	// its own direction and losing sqrt(1 - alpha) per band at every surface it meets (random-incidence absorption,
	// pressure reflection factor). The network carries the reflections of higher order: its feed loses what the
	// diffuse field has lost by the time the image sources cover (RoomLossDesign::designLateFeed). Runs on the
	// solver thread.
	class EarlyReflectionDesign
	{
	public:
		// What belongs to the room alone: room.surface_loss and room.late_loss.
		static void designSurfaces(const RoomAcoustics &acoustics, const RoomAbsorption::SurfaceAbsorption &surfaceAlpha,
								   double sampleRate, RoomConfig &room);
		// What belongs to each instrument, from where it stands: room.images.
		static void designImages(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomConfig &room);
		// What a source's delay must hold at this sample rate: its longest image path in the largest room, or its
		// farthest direct sound.
		static int capacity(double sampleRate);

	private:
		// What one reflection from a surface keeps, sqrt(1 - alpha) per band: its strongest band as a broadband gain,
		// the others by the graphic equalizer.
		static void designSurfaceLoss(const BandAbsorption &alpha, double sampleRate, LineLoss &out);
	};
}
