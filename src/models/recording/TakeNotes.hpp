// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/recording/TakeClip.hpp"
#include "models/recording/TakeFades.hpp"
#include "models/recording/TakeTempo.hpp"

namespace instrument
{
	// What is made of a take: what is heard of it, and how it comes and goes.
	struct TakeShape
	{
		std::vector<TakeClip> clips;
		TakeFades fades;
		bool operator==(const TakeShape &other) const { return clips == other.clips && fades == other.fades; }
	};

	// What is known of a take besides its sound. No clips: nobody touched it.
	struct TakeNotes
	{
		TakeTempo tempo;
		TakeShape shape;
	};
}
