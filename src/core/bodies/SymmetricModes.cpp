// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/SymmetricModes.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace instrument
{
	namespace
	{
		constexpr int SWEEPS = 30;
		constexpr double SETTLED = 1e-22; // of the diagonal, what is left beside it
	}

	SquareMatrix SymmetricModes::lower(const SquareMatrix &positive)
	{
		const int n = positive.size();
		SquareMatrix l(n);
		for (int i = 0; i < n; ++i)
			for (int j = 0; j <= i; ++j)
			{
				double sum = positive(i, j);
				for (int k = 0; k < j; ++k)
					sum -= l(i, k) * l(j, k);
				if (i == j && !(sum > 0.0))
					throw std::domain_error("a mass or a compliance that is not positive");
				l(i, j) = i == j ? std::sqrt(sum) : sum / l(j, j);
			}
		return l;
	}

	void SymmetricModes::lean(SquareMatrix &stiffness, const SquareMatrix &hidden, const SquareMatrix &link)
	{
		const int n = stiffness.size();
		const auto l = lower(hidden);
		SquareMatrix solved = link; // L^-1 B
		for (int column = 0; column < n; ++column)
			for (int i = 0; i < n; ++i)
			{
				double sum = solved(i, column);
				for (int k = 0; k < i; ++k)
					sum -= l(i, k) * solved(k, column);
				solved(i, column) = sum / l(i, i);
			}
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < n; ++j)
				for (int k = 0; k < n; ++k)
					stiffness(i, j) += solved(k, i) * solved(k, j);
	}

	SymmetricModes::SymmetricModes(const SquareMatrix &stiffness, const SquareMatrix &mass)
		: values(static_cast<std::size_t>(stiffness.size())), shapes(stiffness.size())
	{
		const int n = stiffness.size();
		const auto l = lower(mass);
		// A = L^-1 K L^-T, whose modes are L^T u.
		SquareMatrix a = stiffness;
		for (int pass = 0; pass < 2; ++pass)
		{
			for (int column = 0; column < n; ++column)
				for (int i = 0; i < n; ++i)
				{
					double sum = a(i, column);
					for (int k = 0; k < i; ++k)
						sum -= l(i, k) * a(k, column);
					a(i, column) = sum / l(i, i);
				}
			for (int i = 0; i < n; ++i)
				for (int j = 0; j < i; ++j)
					std::swap(a(i, j), a(j, i));
		}
		// Jacobi: each turn clears one cell beside the diagonal. `turned` gathers the turns, one mode per row.
		SquareMatrix turned(n);
		for (int i = 0; i < n; ++i)
			turned(i, i) = 1.0;
		for (int sweep = 0; sweep < SWEEPS; ++sweep)
		{
			double beside = 0.0, along = 0.0;
			for (int i = 0; i < n; ++i)
			{
				along += a(i, i) * a(i, i);
				for (int j = 0; j < i; ++j)
					beside += a(i, j) * a(i, j);
			}
			if (beside <= SETTLED * along)
				break;
			for (int p = 0; p < n; ++p)
				for (int q = p + 1; q < n; ++q)
				{
					if (a(p, q) == 0.0)
						continue;
					const double lean = 0.5 * (a(q, q) - a(p, p)) / a(p, q);
					const double t = (lean >= 0.0 ? 1.0 : -1.0) / (std::abs(lean) + std::sqrt(1.0 + lean * lean));
					const double c = 1.0 / std::sqrt(1.0 + t * t), s = t * c;
					for (int k = 0; k < n; ++k)
					{
						const double x = a(k, p), y = a(k, q);
						a(k, p) = c * x - s * y;
						a(k, q) = s * x + c * y;
					}
					for (int k = 0; k < n; ++k)
					{
						const double x = a(p, k), y = a(q, k);
						a(p, k) = c * x - s * y;
						a(q, k) = s * x + c * y;
						const double u = turned(p, k), v = turned(q, k);
						turned(p, k) = c * u - s * v;
						turned(q, k) = s * u + c * v;
					}
				}
		}
		std::vector<int> order(static_cast<std::size_t>(n));
		std::iota(order.begin(), order.end(), 0);
		std::sort(order.begin(), order.end(), [&a](int i, int j) { return a(i, i) < a(j, j); });
		for (int mode = 0; mode < n; ++mode)
		{
			const int row = order[static_cast<std::size_t>(mode)];
			values[static_cast<std::size_t>(mode)] = a(row, row);
			for (int i = n - 1; i >= 0; --i) // u = L^-T (L^T u)
			{
				double sum = turned(row, i);
				for (int k = i + 1; k < n; ++k)
					sum -= l(k, i) * shapes(mode, k);
				shapes(mode, i) = sum / l(i, i);
			}
		}
	}
}
