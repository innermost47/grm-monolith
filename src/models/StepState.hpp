// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>

namespace instrument
{
	struct StepState
	{
		std::atomic<bool> gate{false};
		std::atomic<float> velocity{0.8f};
		std::atomic<int> note{60};
	};
}
