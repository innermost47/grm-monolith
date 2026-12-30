// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// A key that has moved, and that one module will only feel later.
	struct DelayedKey
	{
		std::int64_t due = 0; // sample of the engine's clock
		int module = 0;
		int key = 0;
		float velocity = 0.0f; // of the press, or of the lift
		bool press = false;
	};
}
