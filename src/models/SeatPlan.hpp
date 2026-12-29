// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/PlaceConstants.hpp"
#include "models/FeelInput.hpp"
#include "models/PlaceParams.hpp"
#include "models/Stand.hpp"

namespace instrument
{
	// A place no GRM module holds: what the player settled for it, and the instruments of its set. None: nobody is there.
	struct SeatPlan
	{
		PlaceParams place;
		int count = 0;
		std::array<Stand, place::MOST_PIECES> stands{};
		int source = 0;
		FeelInput listening;
		double compression = 0.0, ties[NUM_MODULES]{};
	};
}
