// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>

// One side of a meter: it rises at once, falls gently, and its highest point stays for a moment. In shares of the travel.
class PeakHold
{
public:
	// True when what is drawn has moved by more than `step`.
	bool advance(float now, double elapsedSeconds, float step)
	{
		const float before = level, mark = held;
		level = std::max(now, level * std::exp(-RELEASE * static_cast<float>(elapsedSeconds)));
		if (level < step)
			level = 0.0f;
		age += elapsedSeconds;
		if (now >= held)
		{
			held = now;
			age = 0.0;
		}
		else if (age > HOLD_SECONDS)
			held = std::max(level, held - FALL * static_cast<float>(elapsedSeconds));
		return std::abs(level - before) > step || std::abs(held - mark) > step || (level == 0.0f && before != 0.0f);
	}
	float level = 0.0f, held = 0.0f;

private:
	static constexpr float RELEASE = 6.0f, FALL = 0.35f; // 1/s, travels a second
	static constexpr double HOLD_SECONDS = 1.5;
	double age = 0.0;
};
