// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/room/absorption/RoomAbsorption.h"
#include "models/engine/SpotSignals.hpp"
#include "models/room/RoomConfig.hpp"

namespace grmtest
{
	// The room the solver designs for a size and an absorption equal on every surface and in every band (the input
	// the theory -- Sabine, Hopkins-Stryker, Schroeder -- is stated for), every module straight ahead at `distance`:
	// direct sound, early reflections and network.
	class SolvedRoom
	{
	public:
		static instrument::RoomConfig make(double size, double absorption, double distance = instrument::ROOM_SOURCE_DISTANCE_DEFAULT);
		// The same with each kind of surface absorbing its own, every module at this distance and pan.
		static instrument::RoomConfig make(double size, const instrument::RoomAbsorption::SurfaceAbsorption &surfaces, double distance, double pan);
		// The same room with its early reflections alone.
		static instrument::RoomConfig earlyOnly(instrument::RoomConfig config);
		// The same room heard without any direct sound: the reverberant field alone.
		static instrument::RoomConfig withoutDirect(instrument::RoomConfig config);
		// The same room with its network alone: the reflections that follow the image sources.
		static instrument::RoomConfig lateOnly(instrument::RoomConfig config);
		// The same room with its direct sound alone.
		static instrument::RoomConfig directOnly(instrument::RoomConfig config);
		// One sample played by the first module alone, a centred source: what it radiates is (left + right) / sqrt(2),
		// the inverse of the centre's constant-power pan.
		static instrument::SpotSignals firstModule(double left, double right);

	private:
		static void withoutReflections(instrument::RoomConfig &config);
	};
}
