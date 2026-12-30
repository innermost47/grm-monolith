// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "core/room/RoomGeometry.h"
#include "models/modules/Model.hpp"
#include "models/room/RoomStands.hpp"
#include "models/modules/Settings.hpp"

namespace instrument
{
	// What belongs to a place, whoever holds it: who plays it, its level, and where its instruments stand in the room.
	class PlaceSolver
	{
	public:
		static void read(const Settings &settings, const std::string &prefix, PlaceParams &place);
		// Of a place after the modules: its set, each instrument on its spot around the place. Moving the place moves them all.
		static SeatPlan readSeat(const Settings &settings, int place);
		static RoomStands standsOf(const Model &model);
		// The paths of everyone from there to the listener.
		static void design(const RoomGeometry &geometry, double sampleRate, Model &model);
	};
}
