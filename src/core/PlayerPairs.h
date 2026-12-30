// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/Players.hpp"

namespace instrument
{
	// Drums that belong together find each other as soon as both are there; taken apart by hand, they stay so until one of them changes.
	class PlayerPairs
	{
	public:
		using Drums = std::array<int, NUM_MODULES>; // DrumId of each module, DrumFree for what is no drum
		static int drumOf(float body, float drum); // as the knobs say it
		static Players settled(Players players, const Drums &before, const Drums &now);

	private:
		static bool belong(int drum, int other);
	};
}
