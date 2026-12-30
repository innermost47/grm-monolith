// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/ConeTopology.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/topologies/AirColumn.h"

namespace instrument
{
	namespace
	{
		constexpr double MIN_TAPER = 0.05;
		constexpr double MAX_TAPER = 0.95;
		constexpr int BISECTION_STEPS = 40;
	}

	double ConeTopology::taper(const BodyModuleParams &p)
	{
		const double taper = MIN_TAPER + (MAX_TAPER - MIN_TAPER) * p.shape;
		return p.exciter == ExciterLips ? std::clamp(LIPS_NARROWEST_BORE / p.thickness, taper, MAX_TAPER) : taper;
	}

	// Distance from the virtual apex to the narrow end, over the cone length: x1 / L = tau / (1 - tau).
	double ConeTopology::apexRatio(const BodyModuleParams &p)
	{
		const double t = taper(p);
		return t / (1.0 - t);
	}

	// n-th resonance y = kL of a truncated cone closed at the narrow end: tan(y) = -y x1 / L
	// (Fletcher & Rossing, §8.7; Fletcher, "Acoustics of the Australian didjeridu", Australian Aboriginal Studies 1,
	// 1983). One root lies in ((n - 1/2) pi, n pi]: found by bisection.
	double ConeTopology::root(int n, double apex)
	{
		double lo = (n - 0.5) * PI + 1e-9;
		double hi = n * PI;
		for (int i = 0; i < BISECTION_STEPS; ++i)
		{
			const double mid = 0.5 * (lo + hi);
			if (std::tan(mid) + mid * apex < 0.0)
				lo = mid;
			else
				hi = mid;
		}
		return 0.5 * (lo + hi);
	}

	double ConeTopology::fundamental(const BodyModuleParams &p) const
	{
		const double length = p.size + AirColumn::endCorrection(p.thickness);
		return SPEED_OF_SOUND * root(1, apexRatio(p)) / (2.0 * PI * length);
	}

	double ConeTopology::impedance(const BodyModuleParams &p) const
	{
		return AirColumn::impedance(p.thickness);
	}

	double ConeTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double apex = apexRatio(p);
		const double first = root(1, apex);
		const bool blown = p.exciter == ExciterLips;
		for (int n = 1; n <= AirColumn::modes(p); ++n)
		{
			const double y = root(n, apex);
			// Spherical wave from the virtual apex, r in units of the cone length: the lips drive the pressure
			// sin(kr) / kr, the bell radiates the acoustic velocity, proportional to its gradient
			// (kr cos kr - sin kr) / (kr)^2 (both bounded by 1).
			// Lips lean on the bore itself: r2 sin(k (r2 - r)) / r, still at the narrow end, silent at the wide one, and the
			// flow that goes with it, against the section of the wide end.
			const double held = std::sqrt(2.0 / (1.0 - std::sin(2.0 * y) / (2.0 * y)));
			auto pressure = [&](double xi)
			{
				if (blown)
					return held * std::sin(y * (1.0 - xi)) * (1.0 + apex) / (xi + apex);
				const double kr = y * (xi + apex);
				return std::sin(kr) / kr;
			};
			auto velocity = [&](double xi)
			{
				if (blown)
					return held * (std::cos(y * (1.0 - xi)) * (xi + apex) + std::sin(y * (1.0 - xi)) / y) / (1.0 + apex);
				const double kr = y * (xi + apex);
				return (kr * std::cos(kr) - std::sin(kr)) / (kr * kr);
			};
			const double f = f0 * y / first;
			if (f >= modes.upperHz)
				break;
			modes.push({f, pressure(p.pos), velocity(p.pickup), AirColumn::decay(p, f, p.size)});
		}
		return AirColumn::mass(p.thickness, SPEED_OF_SOUND * first / (2.0 * PI * f0));
	}

	// The saxophone family: the bore follows the length but for the cone angle, the length gives what the law asks.
	ScalingLaw ConeTopology::scaling() const
	{
		ScalingLaw law;
		law.thickness = DimensionScaling::scaled(SCALING_CONE_BORE_EXPONENT, SCALING_CONE_BORE_SPREAD);
		return law;
	}
}
