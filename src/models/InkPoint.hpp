// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>

namespace instrument
{
	// Original gesture before pitch and time quantization. Horizontal movement may reverse.
	struct InkPoint
	{
		double quarter = 0.0, pitch = 0.0, elapsed = 0.0;
		// Use the same precision on capture and XML recall, including mouse timestamps.
		static constexpr int DIGITS = 9;
		static InkPoint sample(double beat, double key, double seconds)
		{
			const auto precise = [](double value) { return std::round(value * 1.0e9) / 1.0e9; };
			return {precise(beat), precise(key), precise(seconds)};
		}
		bool operator==(const InkPoint &other) const
		{
			return quarter == other.quarter && pitch == other.pitch && elapsed == other.elapsed;
		}
	};
}
