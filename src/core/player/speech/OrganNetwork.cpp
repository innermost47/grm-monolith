// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/OrganNetwork.h"
#include <algorithm>

namespace instrument
{
	void OrganNetwork::begin(int length, int organs, const double *inertia, const Past *past)
	{
		constexpr double FLOATS = 1e-6; // what nothing asks stays where it is
		n = std::min(length, MOST);
		k = organs;
		band = 2 * k + 1;
		std::fill(left, left + n * k * band, 0.0);
		std::fill(right, right + n * k, 0.0);
		for (int o = 0; o < k; ++o)
		{
			const double square = inertia[o] * inertia[o], weight = square * square;
			for (int i = 0; i < n; ++i)
				row(i * k + o)[0] += FLOATS;
			// A bend at i ties three milliseconds: one, less two, one.
			for (int i = 1; i + 1 < n; ++i)
			{
				double *before = row((i - 1) * k + o), *here = row(i * k + o), *after = row((i + 1) * k + o);
				before[0] += weight;
				here[0] += 4.0 * weight;
				after[0] += weight;
				before[k] -= 2.0 * weight;
				here[k] -= 2.0 * weight;
				before[2 * k] += weight;
			}
			if (past == nullptr)
				continue;
			const auto [last, earlier] = past[o];
			row(o)[0] += 5.0 * weight;
			row(o)[k] -= 2.0 * weight;
			row(k + o)[0] += weight;
			right[o] += weight * (4.0 * last - earlier);
			right[k + o] -= weight * last;
		}
	}

	void OrganNetwork::claim(int from, int to, int organ, double place, double strength)
	{
		for (int i = std::max(0, from); i < std::min(n, to); ++i)
		{
			row(i * k + organ)[0] += strength;
			right[i * k + organ] += strength * place;
		}
	}

	void OrganNetwork::relate(int from, int to, int one, int other, double share, double sum, double strength)
	{
		const int low = std::min(one, other), apart = std::max(one, other) - low;
		for (int i = std::max(0, from); i < std::min(n, to); ++i)
		{
			row(i * k + one)[0] += strength;
			row(i * k + other)[0] += strength * share * share;
			row(i * k + low)[apart] += strength * share;
			right[i * k + one] += strength * sum;
			right[i * k + other] += strength * share * sum;
		}
	}

	// Each node in turn gives what it knows to those after it, then each learns from them.
	void OrganNetwork::settle()
	{
		const int nodes = n * k, reach = band - 1;
		for (int j = 0; j < nodes; ++j)
		{
			double *here = row(j);
			const double pivot = 1.0 / here[0];
			for (int d = 1; d <= std::min(reach, nodes - 1 - j); ++d)
			{
				const double share = here[d] * pivot;
				if (share == 0.0)
					continue;
				double *there = row(j + d);
				for (int e = d; e <= reach; ++e)
					there[e - d] -= share * here[e];
				right[j + d] -= share * right[j];
			}
		}
		for (int j = nodes - 1; j >= 0; --j)
		{
			const double *here = row(j);
			double sum = right[j];
			for (int d = 1; d <= std::min(reach, nodes - 1 - j); ++d)
				sum -= here[d] * right[j + d];
			right[j] = sum / here[0];
		}
	}
}
