// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/StrongModes.h"
#include <algorithm>
#include <cmath>

namespace instrument::light
{
	namespace
	{
		constexpr int APART = PER_OCTAVE / 6; // two semitones
		constexpr float HEARD = 0.2f;		  // of the strongest, as LightBoard measures it
		constexpr double WIDEST_RATIO = 12.0;
	}

	std::vector<StrongMode> StrongModes::of(const std::array<float, PITCHES> &resting, std::size_t most)
	{
		std::vector<int> order;
		for (int p = 0; p < PITCHES; ++p)
			if (resting[static_cast<std::size_t>(p)] >= HEARD)
				order.push_back(p);
		std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return resting[static_cast<std::size_t>(a)] > resting[static_cast<std::size_t>(b)]; });
		std::vector<int> kept;
		for (const int p : order)
			if (kept.size() < most && std::none_of(kept.begin(), kept.end(), [p](int other) { return std::abs(p - other) < APART; }))
				kept.push_back(p);
		std::sort(kept.begin(), kept.end());
		std::vector<StrongMode> modes;
		for (const int p : kept)
			modes.push_back({std::min(WIDEST_RATIO, std::pow(2.0, static_cast<double>(p - kept.front()) / PER_OCTAVE)), resting[static_cast<std::size_t>(p)], p});
		return modes;
	}
}
