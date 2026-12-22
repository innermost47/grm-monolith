// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LoadedHead.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/Bessel.h"
#include "core/DrumConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int MAX_DIAMETERS = 28, CIRCLES = 12;
		constexpr double SCAN_STEP = 0.1, SCAN_END = 34.0; // past the last mode kept
		constexpr int BISECTIONS = 40;
		constexpr double STABLE_STEP = 2.0; // of the slope's term, under the 2.78 Runge-Kutta allows
		constexpr int SERIES_TERMS = 24;
		constexpr double PICKUP_ANGLE = 0.6; // as MembraneTopology: no diameter hides every mode
	}

	LoadedHead::LoadedHead(const DrumHead &head) : spec(head)
	{
		double mass = 0.0;
		for (int i = 0; i <= 2 * STEPS; ++i)
		{
			const double r = i / (2.0 * STEPS);
			density[static_cast<std::size_t>(i)] = 1.0 + 0.5 * (head.loadRatio * head.loadRatio - 1.0) * (1.0 - std::tanh((r - head.loadRadius) / head.loadWidth));
			mass += (i == 0 || i == 2 * STEPS ? 0.5 : 1.0) * density[static_cast<std::size_t>(i)] * 2.0 * r / (2.0 * STEPS);
		}
		mean = mass;

		std::vector<Mode> found;
		for (int m = 0; m <= MAX_DIAMETERS; ++m)
		{
			double low = SCAN_STEP, atLow = integrate(m, low, nullptr);
			for (int circles = 0; circles < CIRCLES && low < SCAN_END;)
			{
				const double high = low + SCAN_STEP, atHigh = integrate(m, high, nullptr);
				if (atLow * atHigh < 0.0)
				{
					double a = low, b = high;
					for (int i = 0; i < BISECTIONS; ++i)
					{
						const double middle = 0.5 * (a + b);
						(integrate(m, middle, nullptr) * atLow > 0.0 ? a : b) = middle;
					}
					Mode mode;
					mode.m = m;
					mode.k = 0.5 * (a + b);
					integrate(m, mode.k, &mode);
					found.push_back(mode);
					++circles;
				}
				low = high;
				atLow = atHigh;
			}
		}
		std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.k < b.k; });
		// A load off the centre splits the pairs of modes with a diameter: measured, not solved here.
		if (spec.offCentre)
		{
			std::vector<Mode> split;
			for (const auto &mode : found)
				for (int half = 0; half < (mode.m > 0 ? 2 : 1); ++half)
					split.push_back(mode);
			found = std::move(split);
		}
		used = std::min(MODES, static_cast<int>(found.size()));
		const double first = found.front().k;
		for (int i = 0; i < used; ++i)
		{
			auto &mode = found[static_cast<std::size_t>(i)];
			mode.ratio = mode.k / first;
			if (i < spec.measuredCount)
				mode.ratio = spec.measured[i];
			modes[static_cast<std::size_t>(i)] = mode;
		}
		for (int i = 1; i < used; ++i)
			modes[static_cast<std::size_t>(i)].ratio = std::max(modes[static_cast<std::size_t>(i)].ratio, modes[static_cast<std::size_t>(i - 1)].ratio);
	}

	// Runge-Kutta from the centre, where R = r^m. Returns R(1); fills the normalised shape when asked.
	double LoadedHead::integrate(int m, double k, Mode *mode) const
	{
		constexpr double h = 1.0 / STEPS;
		// With R = r^m g, g'' = -(2m + 1) g' / r - k^2 sigma g is regular at the centre.
		double g = 1.0, d = 0.0;
		const auto bend = [&](int half, double value, double slope)
		{
			const double r = half * 0.5 * h, source = -k * k * density[static_cast<std::size_t>(half)] * value;
			return half == 0 ? source / (2.0 * m + 2.0) : source - (2.0 * m + 1.0) * slope / r;
		};
		// Near the centre the slope's term is too stiff to integrate, the more so for many diameters: the density is flat
		// there, and g is the power series of the Bessel function.
		const int start = static_cast<int>(std::ceil((2.0 * m + 1.0) / STABLE_STEP));
		const auto series = [&](double r, double &slope)
		{
			const double quarter = -0.25 * k * k * density[0] * r * r;
			double term = 1.0, sum = 1.0;
			slope = 0.0;
			for (int j = 1; j <= SERIES_TERMS; ++j)
			{
				term *= quarter / (j * (m + j));
				sum += term;
				slope += 2.0 * j * term / r;
			}
			return sum;
		};
		g = series(start * h, d);
		if (mode)
		{
			mode->shape[0] = m == 0 ? 1.0 : 0.0;
			double unused = 0.0;
			for (int i = 1; i <= start; ++i)
				mode->shape[static_cast<std::size_t>(i)] = std::pow(i * h, m) * series(i * h, unused);
		}
		for (int i = start; i < STEPS; ++i)
		{
			const int at = 2 * i;
			const double k1 = d, l1 = bend(at, g, d);
			const double k2 = d + 0.5 * h * l1, l2 = bend(at + 1, g + 0.5 * h * k1, k2);
			const double k3 = d + 0.5 * h * l2, l3 = bend(at + 1, g + 0.5 * h * k2, k3);
			const double k4 = d + h * l3, l4 = bend(at + 2, g + h * k3, k4);
			g += h * (k1 + 2.0 * k2 + 2.0 * k3 + k4) / 6.0;
			d += h * (l1 + 2.0 * l2 + 2.0 * l3 + l4) / 6.0;
			if (mode)
				mode->shape[static_cast<std::size_t>(i + 1)] = std::pow((i + 1) * h, m) * g;
		}
		if (mode)
		{
			double energy = 0.0, volume = 0.0;
			for (int i = 1; i < STEPS; ++i)
			{
				const double r = i * h, shape = mode->shape[static_cast<std::size_t>(i)];
				energy += density[static_cast<std::size_t>(2 * i)] * shape * shape * 2.0 * r * h;
				volume += shape * 2.0 * r * h;
			}
			const double norm = std::sqrt(energy * (m == 0 ? 1.0 : 0.5) / mean);
			for (auto &s : mode->shape)
				s /= norm;
			mode->swept = m == 0 ? volume / norm : 0.0;
		}
		return g;
	}

	double LoadedHead::Mode::at(double r) const
	{
		const double place = std::clamp(r, 0.0, 1.0) * STEPS;
		const int i = std::min(static_cast<int>(place), STEPS - 1);
		const double share = place - i;
		return shape[static_cast<std::size_t>(i)] * (1.0 - share) + shape[static_cast<std::size_t>(i + 1)] * share;
	}

	double LoadedHead::cavityRatio(double diameter) const
	{
		return spec.diameter / diameter;
	}

	const LoadedHead *LoadedHead::of(int drum)
	{
		static const auto solved = []
		{
			std::vector<LoadedHead> all;
			for (const auto &head : drums::HEADS)
				all.emplace_back(head);
			return all;
		}();
		return drum <= DrumZones || drum >= DrumCount ? nullptr : &solved[static_cast<std::size_t>(drum)];
	}

	void LoadedHead::write(double f0, double cavityRatio, const DrumStroke &stroke, double position, double patch, double pickup, double loss, ModeBuffer &out) const
	{
		if (spec.cavityHz > 0.0)
		{
			// The air follows the head's mean displacement: a palm in the middle moves it, a finger at the rim does not.
			const double piston = std::pow(1.0 - position * position, drums::AIR_FOCUS);
			out.push({spec.cavityHz * cavityRatio, drums::AIR_PUSH * piston, spec.cavityGain,
					  spec.cavityDecay * loss / spec.loss + stroke.palm, 0.0, 0, true});
		}
		for (int i = 0; i < used; ++i)
		{
			const auto &mode = modes[static_cast<std::size_t>(i)];
			double decay = stroke.palm + (spec.cavityHz > 0.0 ? drums::PISTON_DECAY * mode.swept * mode.swept : 0.0);
			// A mode's mean over a disc is its value at the centre times 2 J1(kw) / kw (mean value of a Helmholtz solution).
			const double across = mode.k * patch;
			const double spread = across > 0.0 ? 2.0 * Bessel::firstKind(1, across) / across : 1.0;
			// Under a resting finger, a pair of modes turns until a diameter passes there; circles cannot.
			if (stroke.finger >= 0.0 && mode.m == 0)
			{
				const double under = mode.at(stroke.finger);
				decay += drums::FINGER_DECAY * under * under;
			}
			const double turned = stroke.finger >= 0.0 && mode.m > 0 ? std::sin(mode.m * drums::FINGER_ANGLE) : 1.0;
			out.push({f0 * mode.ratio, mode.at(position) * turned * spread, mode.at(pickup) * std::cos(mode.m * PICKUP_ANGLE), decay, mode.swept});
		}
	}
}
