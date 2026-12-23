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
	namespace
	{
		double contactShape(int harmonic, double length, double distance, double width)
		{
			const double half = harmonic * PI * width / (2.0 * length);
			const double shape = StringTopology::shape(harmonic, distance / length);
			return width > 0.0 ? shape * std::sin(half) / half : shape;
		}
	}

	void JawariContact::tune(const JawariProfile &profile, ModeBuffer &modes, double length, double mass, bool doublets)
	{
		// Eliminate the higher modes at the target fundamental. Their compliance
		// is in series with the cotton. Only compensate the permanent support:
		// the moving bridge still modulates pitch throughout each pluck.
		const int stride = doublets ? 2 : 1;
		const int count = std::min(modes.count, JIVA_MODE_CAPACITY);
		if (count <= stride)
			return;
		const auto frequency = [&](int k)
		{
			return doublets && k + 1 < count ? std::sqrt(modes.items[k].f * modes.items[k + 1].f) : modes.items[k].f;
		};
		const double fundamental = frequency(0);
		const double stiffness = mass * std::pow(2.0 * PI * fundamental, 2);
		double compliance = stiffness / profile.spring;
		for (int k = stride; k < count; k += stride)
		{
			const double shape = contactShape(1 + k / stride, length, profile.threadPosition, bridge::THREAD_WIDTH);
			const double ratio = frequency(k) / fundamental;
			compliance += shape * shape / (ratio * ratio - 1.0);
		}
		const double first = contactShape(1, length, profile.threadPosition, bridge::THREAD_WIDTH);
		const double scale = 1.0 / std::sqrt(1.0 + first * first / compliance);
		for (auto &mode : modes)
			mode.f *= scale;
	}

	void JawariContact::configure(const JawariProfile &profile, int modes, double length, bool doublets, Row *normal,
		double stepOverMass, double dt)
	{
		reset();
		if (modes <= 0 || modes > JIVA_MODE_CAPACITY || !(length > 0.0))
			return;
		const auto shape = [=](Row &row, double distance, double width)
		{
			for (int k = 0; k < modes; ++k)
			{
				const int harmonic = 1 + (doublets ? k / 2 : k);
				row[k] = contactShape(harmonic, length, distance, width) / (doublets ? SQRT2 : 1.0);
			}
		};
		if (profile.spring > 0.0 && length > profile.distance[0])
		{
			spring = profile.spring;
			shape(cotton, profile.threadPosition, bridge::THREAD_WIDTH);
			// Eliminate the centred spring/dashpot force from the modal equations.
			const double a = 0.5 * stepOverMass * (profile.spring + profile.damping / dt);
			const double divisor = 1.0 + a * std::inner_product(cotton, cotton + modes, cotton, 0.0);
			implicit = a / divisor;
			history = 0.5 * stepOverMass * (profile.spring - profile.damping / dt) / divisor;
		}
		for (int i = 0; i < N && profile.distance[i] < length; ++i)
		{
			auto &row = normal[points];
			shape(row, profile.distance[i], 0.0);
			const double norm = std::sqrt(std::inner_product(row, row + modes, row, 0.0));
			if (!(norm > 0.0))
				continue;
			for (int k = 0; k < modes; ++k)
				row[k] /= norm;
			clearance[points] = profile.gap[i] / norm;
			overlap[points] = implicit > 0.0 ? std::inner_product(row, row + modes, cotton, 0.0) : 0.0;
			for (int j = 0; j <= points; ++j)
				gram[points][j] = gram[j][points] = std::inner_product(row, row + modes, normal[j], 0.0)
					- implicit * overlap[points] * overlap[j];
			++points;
		}
	}

	double JawariContact::storedEnergy(int modes, const double *current, const double *previous) const
	{
		if (spring == 0.0)
			return 0.0;
		// Half-step potential matching the centred spring force in project().
		const double now = std::inner_product(cotton, cotton + modes, current, 0.0);
		const double before = std::inner_product(cotton, cotton + modes, previous, 0.0);
		return 0.25 * spring * (now * now + before * before);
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
		// Inactive barriers can be exactly touching. Bound roundoff by the
		// dot-product magnitude so a zero gap does not reject every active set.
		const double allowance = implicit > 0.0 ? N * std::numeric_limits<double>::epsilon()
			* std::accumulate(lambda, lambda + points, 0.0) : 0.0;
		for (int i = 0; i < points; ++i)
		{
			if (!(lambda[i] >= 0.0) || !std::isfinite(lambda[i]))
				return false;
			if (!(mask & (1 << i)) && std::inner_product(gram[i], gram[i] + points, lambda, 0.0) < rhs[i] - allowance)
				return false;
		}
		return true;
	}

	double JawariContact::project(int modes, const Row *normal, const double *previous, double *next, const double *pickup,
		const double *bridge, double *carried) const
	{
		double rhs[N], lambda[N];
		double delta = 0.0;
		const auto apply = [&](const Row &row, double amount)
		{
			for (int k = 0; k < modes; ++k)
			{
				const double change = row[k] * amount;
				next[k] += change;
				delta += pickup[k] * change;
			}
			if (carried != nullptr)
				*carried += amount * std::inner_product(row, row + modes, bridge, 0.0);
		};
		if (implicit > 0.0)
			apply(cotton, -implicit * std::inner_product(cotton, cotton + modes, next, 0.0)
				- history * std::inner_product(cotton, cotton + modes, previous, 0.0));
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
			return delta;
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
				return delta;
		}
		for (int i = 0; i < points; ++i)
			if (lambda[i] != 0.0)
				apply(normal[i], lambda[i]);
		if (implicit > 0.0)
			apply(cotton, -implicit * std::inner_product(overlap, overlap + points, lambda, 0.0));
		return delta;
	}
}
