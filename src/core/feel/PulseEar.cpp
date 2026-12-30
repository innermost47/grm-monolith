// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/PulseEar.h"
#include <algorithm>
#include <array>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/PocketEar.h"

namespace instrument
{
	namespace
	{
		double share(double value, double from, double to) { return std::clamp((value - from) / (to - from), 0.0, 1.0); }
	}

	Pulse PulseEar::listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket)
	{
		std::array<double, FeelFigure::KEPT> all; // where he struck, fingers that land together once
		int count = 0;
		const double window = std::max(mirror::WINDOW, 2.0 * grid.barQuarters());
		heard.between(now - window, now + 1.0e-9, [&](const FigureStroke &one)
		{
			if (!one.doubtful && (count == 0 || (one.quarter - all[static_cast<std::size_t>(count - 1)]) * secondsPerQuarter >= feel::TOGETHER))
				all[static_cast<std::size_t>(count++)] = one.quarter;
		});
		if (count < 2)
			return {};

		// How close together they fall round the places of a grid, whatever that grid: the length of their mean on a circle.
		const auto gathers = [&](double apart)
		{
			double x = 0.0, y = 0.0;
			for (int i = 0; i < count; ++i)
			{
				const double angle = 2.0 * PI * PocketEar::straight(pocket, grid, all[static_cast<std::size_t>(i)] - origin) / apart;
				x += std::cos(angle);
				y += std::sin(angle);
			}
			return std::hypot(x, y) / count;
		};
		const double sixteenths = 0.25 * secondsPerQuarter >= mirror::FINEST ? 0.25 : 0.5;
		const double placed = std::max(gathers(sixteenths), gathers(1.0 / 3.0));

		// How many come back where they were in the bar before.
		int could = 0, back = 0;
		for (int i = 0; i < count; ++i)
		{
			const double before = all[static_cast<std::size_t>(i)] - grid.barQuarters();
			if (before < all[0] - mirror::AGAIN / secondsPerQuarter)
				continue;
			++could;
			back += std::any_of(all.begin(), all.begin() + count, [&](double other) { return std::abs(other - before) * secondsPerQuarter <= mirror::AGAIN; }) ? 1 : 0;
		}
		const double returns = could > 2 ? static_cast<double>(back) / could : 0.0;

		// A stretch that fast, and not only a grace note.
		int run = 0;
		for (int i = 0; i < count; ++i)
			run += (now - all[static_cast<std::size_t>(i)]) * secondsPerQuarter < mirror::RUN ? 1 : 0;

		const double clear = std::max(share(placed, mirror::SCATTERED, mirror::GATHERED), share(returns, mirror::RARELY, mirror::ALWAYS));
		const double since = std::max(0.0, now - all[static_cast<std::size_t>(count - 1)] - 0.5 * grid.barQuarters());
		const double sure = std::exp(-since / mirror::FORGETS) * std::max(0.0, count - 2.0) / (count - 2.0 + mirror::KNOWN);
		Pulse found;
		found.running = share(run / mirror::RUN, mirror::FAST, mirror::FASTEST);
		found.clear = sure * std::max(clear, found.running);
		found.floating = sure * (1.0 - std::max(clear, found.running));
		return found;
	}
}
