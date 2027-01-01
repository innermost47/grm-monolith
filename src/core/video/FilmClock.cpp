// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/FilmClock.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void FilmClock::begin(double sampleRate)
	{
		rate = sampleRate;
		heard.store(0);
		longest.store(0.0);
		began.store(wall());
	}

	void FilmClock::pass(int frames)
	{
		const auto before = heard.load(std::memory_order_relaxed);
		const double found = wall() - static_cast<double>(before) / rate, known = began.load(std::memory_order_relaxed), error = found - known;
		began.store(before == 0 || std::abs(error) > LOST ? found : known + FOLLOWS * error, std::memory_order_relaxed);
		longest.store(frames / rate, std::memory_order_relaxed);
		heard.store(before + frames, std::memory_order_release);
	}

	double FilmClock::now() const
	{
		const double sure = static_cast<double>(heard.load(std::memory_order_acquire)) / rate;
		return std::clamp(wall() - began.load(std::memory_order_relaxed), 0.0, sure + (sure > 0.0 ? (AHEAD - 1.0) * longest.load(std::memory_order_relaxed) : 0.0));
	}
}
