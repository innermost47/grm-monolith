// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/DrumId.hpp"

namespace instrument
{
	// What a module is under the hands of a musician.
	struct PlayerPart
	{
		int drum = DrumFree;	 // DrumId, DrumFree for what is no drum
		bool percussion = false; // struck or shaken: it leaves a hand for another one

		bool operator==(const PlayerPart &other) const { return drum == other.drum && percussion == other.percussion; }
		bool operator!=(const PlayerPart &other) const { return !(*this == other); }
	};
}
