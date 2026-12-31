// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/SlicedFolds.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "core/simd/FoldKernels.h"

namespace instrument
{
	namespace
	{
		constexpr double BODY_DAMPING = 0.1; // of critical
		constexpr int SLICES = FoldSlices::COUNT;
		constexpr double EACH = 1.0 / SLICES, STRING = SLICES / (PI * PI); // of a spring that stands for a whole string, between two slices
	}

	void SlicedFolds::reset()
	{
		for (auto &side : sides)
			for (double *all : {side.lower, side.upper, side.body, side.lowerSpeed, side.upperSpeed, side.bodySpeed})
				std::fill(all, all + FoldSlices::ROOM, 0.0);
		opened = swing = 0.0;
	}

	void SlicedFolds::ragged(double share)
	{
		constexpr double UNEVEN[2][SLICES] = {{0.9, -0.7, 0.2, -1.3, 1.1, -0.4, 0.6}, {-0.8, 0.5, 1.2, -0.3, -1.1, 0.8, -0.5}}; // drawn once, mean 0 or so
		for (int side = 0; side < 2; ++side)
			for (int i = 0; i < SLICES; ++i)
				sides[side].own[i + 1] = std::exp(share * UNEVEN[side][i]);
	}

	void SlicedFolds::hold(const FoldMechanics &folds)
	{
		held = folds;
		const auto layer = [&](double mass, double spring, double string, double ratio, double height)
		{
			const double m = mass * EACH, k = spring * EACH, damping = 2.0 * std::sqrt(m * k);
			return FoldLayer{1.0 / m, (spring - string) * EACH, held.contact * k, string * STRING, ratio * damping, held.contactDamping * damping, height * held.length * EACH};
		};
		lower = layer(held.lowerMass, held.lowerSpring, held.lowerString, held.lowerDamping, held.lowerHeight);
		upper = layer(held.upperMass, held.upperSpring, held.upperString, held.upperDamping, held.height - held.lowerHeight);
		body = layer(held.bodyMass, held.bodySpring, held.bodyString, BODY_DAMPING, 0.0);
	}

	// Half of what lies between the two edges at each slice: fixed in front and at the cartilages.
	void SlicedFolds::between(GlottisSlices &half) const
	{
		half.lower[0] = half.upper[0] = rest;
		half.lower[SLICES + 1] = half.upper[SLICES + 1] = rest + 2.0 * gap;
		for (int i = 1; i <= SLICES; ++i)
		{
			const double line = rest + 2.0 * gap * (i - 0.5) / SLICES;
			half.lower[i] = line + 0.5 * (sides[0].lower[i] + sides[1].lower[i]);
			half.upper[i] = line + 0.5 * (sides[0].upper[i] + sides[1].upper[i]);
		}
	}

	FoldStep SlicedFolds::stepOf(double tension) const
	{
		const double damping = std::sqrt(tension);
		const auto pulled = [=](FoldLayer l)
		{
			for (double *spring : {&l.spring, &l.contact, &l.string})
				*spring *= tension;
			l.damping *= damping;
			l.touching *= damping;
			return l;
		};
		return {pulled(lower), pulled(upper), pulled(body), held.link * tension * EACH, held.hardening, 0.0, 0.0, 0.0};
	}

	void SlicedFolds::move(double under, double above, double tension, double dt, int steps)
	{
		const auto &kernels = FoldKernels::get();
		FoldStep pull[2] = {stepOf(tension * (1.0 + uneven)), stepOf(tension / (1.0 + uneven))};
		for (auto &step : pull)
		{
			step.under = under;
			step.above = above;
			step.dt = dt;
		}
		GlottisSlices half;
		for (int n = 0; n < steps; ++n)
		{
			between(half);
			for (int side = 0; side < 2; ++side)
				kernels.move(sides[side], half, pull[side]);
		}
		between(half);
		opened = 2.0 * held.length / SLICES * std::min(kernels.area(half.lower), kernels.area(half.upper));
		swing = 0.0;
		for (int i = 1; i <= SLICES; ++i)
			swing += 0.5 / SLICES * (sides[0].lower[i] + sides[1].lower[i]);
	}
}
