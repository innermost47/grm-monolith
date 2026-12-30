// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/reference/FineString.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <numeric>
#include "core/bodies/topologies/StringTopology.h"
#include "models/engine/ModeBuffer.hpp"

namespace grmtest
{
	namespace
	{
		constexpr int MODES = 300, STEPS = 16, PASSES = 400;
		constexpr double CLOSED = 1e-13; // m
	}

	FineString::FineString(const instrument::BodyModuleParams &string, double hz, const instrument::JawariProfile &curve, double sampleRate)
		: h(1.0 / (sampleRate * STEPS))
	{
		using namespace instrument;
		auto modes = std::make_unique<ModeBuffer>();
		modes->stringLimit = MODES;
		modes->upperHz = MODE_NYQUIST_RATIO / h;
		mass = StringTopology().computeModes(string, hz, *modes);
		const double length = mass / StringTopology::linearDensity(string);
		for (const auto &mode : *modes)
		{
			const double radius = std::exp(-string.wire.rate(mode.f) * h);
			omega.push_back(2.0 * PI * mode.f);
			a1.push_back(2.0 * radius * std::cos(omega.back() * h));
			a2.push_back(radius * radius);
			driven.push_back(mode.at_e * h * h / mass);
		}
		now.assign(omega.size(), 0.0);
		before = next = now;
		for (int i = 0; i < POINTS; ++i)
		{
			gap[i] = curve.gap[i];
			for (int k = 0; k < static_cast<int>(omega.size()); ++k)
				rows[i].push_back(StringTopology::shape(k + 1, curve.distance[i] / length));
			for (int j = 0; j <= i; ++j)
				gram[i][j] = gram[j][i] = std::inner_product(rows[i].begin(), rows[i].end(), rows[j].begin(), 0.0);
		}
	}

	double FineString::at(int point, const std::vector<double> &shape) const
	{
		return std::inner_product(shape.begin(), shape.end(), rows[point].begin(), gap[point]);
	}

	void FineString::step(double force)
	{
		for (std::size_t k = 0; k < now.size(); ++k)
			next[k] = a1[k] * now[k] - a2[k] * before[k] + driven[k] * force;
		// A point that would enter the curve stops where it is; the reactions that do so only push.
		double wanted[POINTS]{}, push[POINTS]{};
		bool touches = false;
		for (int i = 0; i < POINTS; ++i)
			if (const double free = at(i, next); free < 0.0)
			{
				wanted[i] = at(i, now) - free;
				touches = true;
			}
			else
				wanted[i] = -free;
		if (touches)
		{
			for (int pass = 0; pass < PASSES; ++pass)
			{
				double moved = 0.0;
				for (int i = 0; i < POINTS; ++i)
				{
					double left = wanted[i];
					for (int j = 0; j < POINTS; ++j)
						if (j != i)
							left -= gram[i][j] * push[j];
					const double better = std::max(0.0, left / gram[i][i]);
					moved = std::max(moved, std::abs(better - push[i]) * gram[i][i]);
					push[i] = better;
				}
				if (moved < CLOSED)
					break;
			}
			for (int i = 0; i < POINTS; ++i)
				if (push[i] > 0.0)
					for (std::size_t k = 0; k < next.size(); ++k)
						next[k] += rows[i][k] * push[i];
		}
		before.swap(now);
		now.swap(next);
	}

	void FineString::tick(double force)
	{
		for (int s = 0; s < STEPS; ++s)
			step(force);
	}

	double FineString::energy(int modes) const
	{
		double sum = 0.0;
		for (int k = 0; k < std::min(modes, static_cast<int>(now.size())); ++k)
		{
			const double angle = 0.5 * omega[k] * h, x = std::sin(angle) * (now[k] + before[k]), y = std::cos(angle) * (now[k] - before[k]);
			sum += x * x + y * y;
		}
		return 0.5 * mass * sum / (h * h);
	}
}
