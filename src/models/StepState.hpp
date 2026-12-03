// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>

namespace instrument
{
	// One step of a track. A slide ties the step to the next one: the note is not released, the next one glides in
	// without a new attack (only meaningful on a gated step).
	struct StepState
	{
		std::atomic<bool> gate{false};
		std::atomic<bool> slide{false};
		std::atomic<float> velocity{0.8f};
		std::atomic<int> note{60};
	};
}
