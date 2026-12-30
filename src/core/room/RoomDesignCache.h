// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomConfig.hpp"
#include "models/room/RoomFinish.hpp"

namespace instrument
{
	// The room's own design (its network, what each surface takes from a reflection, the network's late feed):
	// dozens of graphic equalizers, most of a solve's time, that only the room's size, its finish and the sample
	// rate change. Kept between solves on the solver thread, so a module's parameters (its distance, its pan) are
	// heard without designing the room again.
	class RoomDesignCache
	{
	public:
		// The room's design for these inputs: designed when one of them has changed since the last call, reused
		// otherwise. The modules' own paths (direct sound, image sources) are left for the caller.
		const RoomConfig &design(double size, const RoomFinish &finish, double sampleRate);

	private:
		bool holds(double size, const RoomFinish &finish, double sampleRate) const;

		bool valid = false;
		double designedSize = 0.0;
		double designedRate = 0.0;
		RoomFinish designedFinish;
		RoomConfig room;
	};
}
