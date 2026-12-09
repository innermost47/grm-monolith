// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/ModuleSignals.hpp"
#include "models/RoomConfig.hpp"

namespace grmtest
{
	// The network the solver designs for a room size and a mean absorption equal in every band (the input the
	// theory -- Sabine, Hopkins-Stryker, Schroeder -- is stated for), every module straight ahead at `distance`.
	class SolvedRoom
	{
	public:
		static instrument::RoomConfig make(double size, double absorption, double distance = instrument::ROOM_SOURCE_DISTANCE_DEFAULT);
		// The same room heard without any direct sound: the reverberant field alone.
		static instrument::RoomConfig withoutDirect(instrument::RoomConfig config);
		// One sample played by the first module alone.
		static instrument::ModuleSignals firstModule(double left, double right);
	};
}
