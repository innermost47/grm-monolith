// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/JawariContact.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include "core/topologies/StringTopology.h"

namespace instrument
{
	void JawariContact::configure(const JawariProfile &profile, int modes, double length, bool doublets, Row *normal)
	{
		reset();
		if (modes <= 0 || modes > MODES_PER_MODULE || !(length > 0.0))
			return;
		for (int i = 0; i < N && profile.distance[i] < length; ++i)
		{
			const double x = profile.distance[i] / length;
			auto &row = normal[points];
			for (int k = 0; k < modes; ++k)
			{
				const int harmonic = 1 + (doublets ? k / 2 : k);
				row[k] = StringTopology::shape(harmonic, x) / (doublets ? SQRT2 : 1.0);
			}
			const double norm = std::sqrt(std::inner_product(row, row + modes, row, 0.0));
			if (!(norm > 0.0))
				continue;
			for (int k = 0; k < modes; ++k)
				row[k] /= norm;
			clearance[points] = profile.gap[i] / norm;
			for (int j = 0; j <= points; ++j)
				gram[points][j] = gram[j][points] = std::inner_product(row, row + modes, normal[j], 0.0);
			++points;
		}
	}

	// Fixed-size elimination of the GRM sum relations G lambda = rhs
	// restricted to a candidate set of closed contacts. G = C C^T.
	// Dependent rows are common on short wires with few retained modes.
	bool JawariContact::solve(int mask, const double *rhs, double *lambda) const
	{
		int index[N], n = 0;
		for (int i = 0; i < points; ++i)
		{
			lambda[i] = 0.0;
			if (mask & (1 << i))
				index[n++] = i;
		}
		if (n == 1)
			lambda[index[0]] = rhs[index[0]] / gram[index[0]][index[0]];
		else
		{
			double lower[N][N], y[N];
			for (int i = 0; i < n; ++i)
			{
				double value = rhs[index[i]];
				for (int j = 0; j <= i; ++j)
				{
					double entry = gram[index[i]][index[j]];
					for (int k = 0; k < j; ++k)
						entry -= lower[i][k] * lower[j][k];
					if (i == j)
					{
						if (entry <= N * std::numeric_limits<double>::epsilon())
							return false;
						lower[i][i] = std::sqrt(entry);
					}
					else
					{
						lower[i][j] = entry / lower[j][j];
						value -= lower[i][j] * y[j];
					}
				}
				y[i] = value / lower[i][i];
			}
			for (int i = n - 1; i >= 0; --i)
			{
				double value = y[i];
				for (int j = i + 1; j < n; ++j)
					value -= lower[j][i] * lambda[index[j]];
				lambda[index[i]] = value / lower[i][i];
			}
		}
		for (int i = 0; i < points; ++i)
		{
			if (!(lambda[i] >= 0.0))
				return false;
			if (!(mask & (1 << i)) && std::inner_product(gram[i], gram[i] + points, lambda, 0.0) < rhs[i])
				return false;
		}
		return true;
	}

	double JawariContact::project(int modes, const Row *normal, const double *previous, double *next, const double *pickup) const
	{
		double rhs[N], lambda[N];
		int focus = -1;
		for (int i = 0; i < points; ++i)
		{
			const auto &row = normal[i];
			rhs[i] = -clearance[i] - std::inner_product(row, row + modes, next, 0.0);
			if (rhs[i] > 0.0)
			{
				// A moving support or a live geometry edit can move the previous
				// endpoint through the barrier. Never do positive contact work
				// by pushing it back past that endpoint in a single step.
				const double oldGap = clearance[i] + std::inner_product(row, row + modes, previous, 0.0);
				rhs[i] += std::min(0.0, oldGap);
				if (rhs[i] > 0.0 && (focus < 0 || rhs[i] > rhs[focus]))
					focus = i;
			}
		}
		if (focus < 0)
			return 0.0;
		// The closest half-space usually suffices. The small fixed contact
		// grid allows an exact bounded search even when several meet at once.
		const int first = 1 << focus;
		if (!solve(first, rhs, lambda))
		{
			int mask = 1;
			for (; mask < (1 << points); ++mask)
				if (mask != first && solve(mask, rhs, lambda))
					break;
			if (mask == (1 << points))
				return 0.0;
		}
		double delta = 0.0;
		for (int i = 0; i < points; ++i)
		{
			if (lambda[i] == 0.0)
				continue;
			for (int k = 0; k < modes; ++k)
			{
				const double change = normal[i][k] * lambda[i];
				next[k] += change;
				delta += pickup[k] * change;
			}
		}
		return delta;
	}
}
