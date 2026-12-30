// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/modules/PlayerPart.hpp"
#include "models/modules/Players.hpp"

namespace instrument
{
	// Which ties two hands can hold: two percussions, no more. A sitar and tablas are two musicians who listen to each other. Drums that
	// belong together find each other as soon as both are there; taken apart by hand, they stay so until one of them changes.
	class PlayerPairs
	{
	public:
		using Parts = std::array<PlayerPart, NUM_MODULES>;
		static PlayerPart partOf(int body, int exciter, int drum);
		static Players allowed(const Players &asked, const Parts &parts); // whoever tied them, a project or an automation
		static Players settled(Players players, const Parts &before, const Parts &now);

	private:
		static bool belong(const PlayerPart &one, const PlayerPart &other);
	};
}
