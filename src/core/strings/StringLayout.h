// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/strings/LaidString.hpp"
#include "models/strings/StringSet.hpp"

namespace instrument
{
	// The strings of an instrument as they lie on it, for whoever draws them.
	class StringLayout
	{
	public:
		// Those its notes are played on, in the order StringSetSolver counts them. None without a set.
		static std::vector<LaidString> played(StringSet set, int matter = -1); // courses::AS_BUILT
		// The open strings of its rhythm, as chikari counts them, where the network put their pins.
		static std::vector<LaidString> drones(StringSet set, int raga, bool includePa);
		// The sympathetic ones, one for each choice of the tarab page.
		static std::vector<LaidString> sympathetic(StringSet set, int raga, int tonic, const std::vector<int> &choices);
	};
}
