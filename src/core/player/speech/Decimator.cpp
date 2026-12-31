// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Decimator.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	void Decimator::start(int times)
	{
		std::fill(ring, ring + REACH * MOST, 0.0);
		at = 0;
		if (times == faster)
			return;
		faster = times;
		length = times == 1 ? 1 : REACH * times;
		taps[0] = 1.0;
		if (times == 1)
			return;
		constexpr double EDGE = 0.44; // of the rate of the host: half-way down
		double sum = 0.0;
		for (int i = 0; i < length; ++i)
		{
			const double x = (i - 0.5 * (length - 1)) / times, angle = 2.0 * PI * EDGE * x, way = 2.0 * PI * (i + 0.5) / length;
			taps[i] = (std::abs(angle) < 1e-9 ? 1.0 : std::sin(angle) / angle) * (0.42 - 0.5 * std::cos(way) + 0.08 * std::cos(2.0 * way)); // Blackman
			sum += taps[i];
		}
		for (int i = 0; i < length; ++i)
			taps[i] /= sum;
	}

	double Decimator::out() const
	{
		double sum = 0.0;
		const int first = at + 1, before = length - first;
		for (int i = 0; i < before; ++i)
			sum += taps[i] * ring[first + i];
		for (int i = 0; i < first; ++i)
			sum += taps[before + i] * ring[i];
		return sum;
	}
}
