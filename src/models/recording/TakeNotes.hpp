// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/recording/TakeClip.hpp"
#include "models/recording/TakeFades.hpp"
#include "models/recording/TakeLevels.hpp"
#include "models/recording/TakePolish.hpp"
#include "models/recording/TakeTempo.hpp"

namespace instrument
{
	// What is made of a take: what is heard of it, how it comes and goes, its last touch.
	struct TakeShape
	{
		std::vector<TakeClip> clips;
		TakeFades fades;
		TakePolish polish;
		bool operator==(const TakeShape &other) const { return clips == other.clips && fades == other.fades && polish == other.polish; }
	};

	// What is known of a take besides its sound. No clips: nobody touched it.
	struct TakeNotes
	{
		TakeTempo tempo;
		TakeShape shape;
		TakeLevels levels; // of that shape
	};
}
