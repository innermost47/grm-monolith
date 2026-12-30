// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/mix/InputConstants.hpp"

namespace instrument
{
	// Where the engine writes a block: the main stereo mix (always), and each place's own stereo stem when the
	// host enabled its output (nullptr otherwise). Pointers are the start of the block.
	struct OutputBuses
	{
		float *mainLeft = nullptr;
		float *mainRight = nullptr; // nullptr: mono main
		float *placeLeft[place::COUNT] = {};
		float *placeRight[place::COUNT] = {};
		const float *inputs[input::CHANNELS]{}; // read before writing this sample to the shared host buffer

		bool hasStem(int place) const { return placeLeft[place] != nullptr; }
	};
}
