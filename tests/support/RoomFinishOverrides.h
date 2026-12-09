// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace grmtest
{
	// Parameter overrides that build a room from its materials, by material id (never by choice index).
	class RoomFinishOverrides
	{
	public:
		using Overrides = std::vector<std::pair<std::string, float>>;

		// One material per surface (walls, floor, ceiling) and the share of the floor that is furnished.
		static void append(Overrides &out, int walls, int floor, int ceiling, double furnishedShare);
		// The most absorbing material on every surface, fully furnished: the deadest room.
		static void appendDeadest(Overrides &out);
	};
}
