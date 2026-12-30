// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include "core/mix/InputConstants.hpp"

namespace instrument
{
	// Shared by mono and stereo menu rows. Reading a signal never enables the monitor path.
	struct InputLevels
	{
		std::atomic<int> readers{0};
		std::atomic<float> peaks[input::CHANNELS]{};
		void clear()
		{
			for (auto &peak : peaks)
				peak.store(0.0f, std::memory_order_relaxed);
		}
	};
}
