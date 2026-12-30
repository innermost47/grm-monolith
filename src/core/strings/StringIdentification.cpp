// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/StringIdentification.h"
#include <cmath>
#include <stdexcept>
#include <string>
#include "grm.hpp"

namespace instrument
{
	std::optional<StringEstimate> StringIdentification::identify(const std::vector<PartialMeasurement> &partials)
	{
		if (partials.size() < 2)
			return std::nullopt;

		// The squared reduced frequencies lie on a line in n² (Fletcher).
		// Use a centred slope for initialization only. Nonpositive slope or
		// coincident orders cannot identify a positive dispersion coefficient.
		double meanX = 0.0, meanY = 0.0, xx = 0.0, xy = 0.0;
		int count = 0;
		for (const auto &peak : partials)
		{
			if (peak.order < 1 || !(peak.hz > 0.0 && peak.sigmaHz > 0.0) ||
				!std::isfinite(peak.hz) || !std::isfinite(peak.sigmaHz))
				return std::nullopt;
			const double n = peak.order;
			const double x = n * n, y = (peak.hz / n) * (peak.hz / n);
			const double delta = x - meanX;
			++count;
			meanX += delta / count;
			meanY += (y - meanY) / count;
			xx += delta * (x - meanX);
			xy += delta * (y - meanY);
		}
		if (!(xx > 0.0 && xy > 0.0))
			return std::nullopt;
		const double slope = xy / xx;
		const double intercept = meanY - slope * meanX;
		if (!(intercept > 0.0 && slope / intercept > 0.0) || !std::isfinite(intercept) || !std::isfinite(slope / intercept))
			return std::nullopt;

		grm::Network network;
		const int base = network.add_node("ideal", std::sqrt(intercept));
		const int dispersion = network.add_node("B", slope / intercept);
		for (const auto &peak : partials)
		{
			const double n = peak.order, observed = peak.hz;
			network.add_fn("partial " + std::to_string(peak.order), {"ideal", "B"},
				[=](const grm::Values &v)
				{
					return n * v[base] * std::sqrt(1.0 + n * n * v[dispersion]) - observed;
				}, peak.sigmaHz);
		}
		grm::Result result;
		try
		{
			result = network.solve();
		}
		catch (const std::domain_error &)
		{
			return std::nullopt;
		}
		if (!result.converged || !std::isfinite(result.cost))
			return std::nullopt;
		const double f = result.values[base], b = result.values[dispersion];
		const double sf = f * result.uncertainty[base], sb = b * result.uncertainty[dispersion];
		if (!(f > 0.0 && b > 0.0 && sf > 0.0 && sb > 0.0) || !std::isfinite(f + b + sf + sb))
			return std::nullopt;
		return StringEstimate{f, b, sf, sb, result.cost};
	}
}
