// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>

namespace instrument
{
	// One audio writer. The display skips an update if another attack arrives while reading.
	struct AttackTrace
	{
		std::atomic<std::uint64_t> revision{0};
		std::atomic<double> start{-1.0}, end{-1.0}, quarter{-1.0};
		std::atomic<float> strength{0.0f};
	};

	struct AttackMoment
	{
		double start = -1.0, end = -1.0, quarter = -1.0;
		float strength = 0.0f;
	};
}
