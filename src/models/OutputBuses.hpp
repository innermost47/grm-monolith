// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// Where the engine writes a block: the main stereo mix (always), and each module's own stereo stem when the
	// host enabled its output (nullptr otherwise). Pointers are the start of the block.
	struct OutputBuses
	{
		float *mainLeft = nullptr;
		float *mainRight = nullptr; // nullptr: mono main
		float *moduleLeft[NUM_MODULES] = {};
		float *moduleRight[NUM_MODULES] = {};

		bool hasStem(int module) const { return moduleLeft[module] != nullptr; }
	};
}
