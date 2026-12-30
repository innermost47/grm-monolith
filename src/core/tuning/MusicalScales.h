// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/tuning/MusicalScale.hpp"

namespace instrument
{
	// The scales a melody can be drawn in: the modes of the major scale and of the two minor ones, the pentatonic ones, a few others,
	// and the ragas of the tarab.
	class MusicalScales
	{
	public:
		static const std::vector<MusicalScale> &all();
		static int find(const std::string &name); // the usual one when there is none by that name
		static int usual();
	};
}
