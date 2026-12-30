// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_core/juce_core.h>
#include "models/recording/TakeLevels.hpp"
#include "models/recording/TakePolish.hpp"
#include "models/recording/TakeProgram.hpp"

namespace instrument
{
	// All it takes to hear a take as it was made: which one, what is heard of it, its last touch.
	struct TakeRecipe
	{
		juce::File take;
		std::shared_ptr<const TakeProgram> program;
		TakePolish polish;
		TakeLevels levels;
	};
}
