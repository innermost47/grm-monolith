// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "models/Model.hpp"

namespace instrument
{
	// A pattern's sound solved ahead of its bar line: the pattern, the version of its sound (PatternSounds) and
	// the model.
	struct PatternModel
	{
		int pattern = -1;
		std::uint32_t version = 0;
		Model model;
	};
}
