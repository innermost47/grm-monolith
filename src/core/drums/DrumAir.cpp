// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/DrumAir.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int BISECTIONS = 40;
	}

	int DrumAir::solve(const DrumHead &drum, double diameter, double headMass, const double *circleHz, const double *swept, int count,
					   std::array<AirMode, MODES> &modes)
	{
		// The whole drum at another size: volumes grow with its cube, the throat's inertance falls as it widens.
		const double scale = diameter / drum.diameter;
		const double area = 0.25 * PI * diameter * diameter;
		const double spring = AIR_DENSITY * SPEED_OF_SOUND * SPEED_OF_SOUND / (drum.shellVolume * scale * scale * scale);
		const double throat = 2.0 * PI * drum.throatHz / scale;
		const double inertance = spring / (throat * throat);
		count = std::min(count, MODES - 1);

		double pole[MODES] = {}, push[MODES] = {};
		for (int n = 0; n < count; ++n)
		{
			const double w = 2.0 * PI * circleHz[n];
			pole[n] = w * w;
			push[n] = area * swept[n];
		}
		const auto balance = [&](double squared)
		{
			double sum = 1.0 / (inertance * squared);
			for (int n = 0; n < count; ++n)
				sum -= push[n] * push[n] / (headMass * (pole[n] - squared));
			return spring * sum - 1.0;
		};
		for (int i = 0; i <= count; ++i)
		{
			// It falls from +inf to -inf between two poles, and to -1 past the last one.
			double low = i > 0 ? pole[i - 1] : 0.0, high = i < count ? pole[i] : 4.0 * std::max(low, throat * throat);
			for (int step = 0; step < BISECTIONS; ++step)
			{
				const double middle = 0.5 * (low + high);
				(balance(middle) > 0.0 ? low : high) = middle;
			}
			const double squared = 0.5 * (low + high);
			auto &mode = modes[static_cast<std::size_t>(i)];
			mode = {};
			double flow = 1.0 / (inertance * squared), energy = inertance * flow * flow / headMass; // for p = -1
			for (int n = 0; n < count; ++n)
			{
				const double q = push[n] / (headMass * (pole[n] - squared));
				mode.head[static_cast<std::size_t>(n)] = q;
				mode.skin += q * q;
			}
			energy += mode.skin;
			const double norm = 1.0 / std::sqrt(energy);
			mode.skin /= energy;
			for (int n = 0; n < count; ++n)
			{
				auto &q = mode.head[static_cast<std::size_t>(n)];
				q *= norm;
				mode.outflow += push[n] * q;
			}
			mode.outflow -= flow * norm;
			const double w = std::sqrt(squared);
			mode.hz = w / (2.0 * PI);
			// A source small against its wavelength radiates (rho w^2 / 4 pi c) Q^2, never more than a plane wave would.
			const double resistance = std::min(AIR_DENSITY * squared / (4.0 * PI * SPEED_OF_SOUND), AIR_DENSITY * SPEED_OF_SOUND / area);
			mode.radiated = 0.5 * resistance * mode.outflow * mode.outflow / headMass;
		}
		return count + 1;
	}
}
