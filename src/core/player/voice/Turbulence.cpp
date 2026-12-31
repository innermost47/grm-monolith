// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Turbulence.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/voice/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		// The level is that of Flanagan (Speech Analysis, 1972) for 35 m/s through 0.05 cm^2, a whisper.
		constexpr double CRITICAL_REYNOLDS = 1200.0, LEVEL = 0.115; // Pa over (m/s)^3 m
		constexpr double RATE = 20000.0; // Hz, at which those numbers follow one another
		constexpr double FASTEST = 150.0; // m/s: a passage that shuts in one sample does not fire its air faster than a cough does (estimate)
		constexpr double STROUHAL = 0.14; // most of the noise lies under this many times speed over width: 2200 Hz for that whisper
	}

	double Turbulence::next(double flow, double area, double dt, double slim, double thin)
	{
		const double reynolds = 2.0 * std::abs(flow) * anatomy::AIR_DENSITY / (std::sqrt(area * PI) * slim * anatomy::AIR_VISCOSITY);
		const double calm = CRITICAL_REYNOLDS / std::max(reynolds, CRITICAL_REYNOLDS), speed = std::min(std::abs(flow) / area, FASTEST), width = std::sqrt(area);
		const double hiss = calm < 1.0 ? (1.0 - calm * calm) * LEVEL * speed * speed * speed * width * gauss(random) / std::sqrt(RATE * dt * thin) : 0.0;
		// Eddies `thin` times smaller than the passage turn that much faster; they hold no more power, it is spread wider.
		const double turn = 2.0 * PI * STROUHAL * speed * slim * thin / width * dt;
		pressure += turn / (1.0 + turn) * (hiss - pressure);
		return pressure;
	}
}
