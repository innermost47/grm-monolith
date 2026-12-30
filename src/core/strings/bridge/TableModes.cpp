// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/bridge/TableModes.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int RINGS = 14, SPOKES = 14; // of the grid over a quarter of the table: exact for every product of two motions
		constexpr int NODES = RINGS * SPOKES;

		// A Legendre polynomial and its first two derivatives.
		struct Wave
		{
			double value = 1.0, slope = 0.0, bend = 0.0;
		};
		std::array<Wave, TableModes::DEGREE + 1> waves(double x)
		{
			std::array<Wave, TableModes::DEGREE + 1> p{};
			p[1] = {x, 1.0, 0.0};
			for (std::size_t n = 1; n + 1 < p.size(); ++n)
			{
				const double k = static_cast<double>(n);
				p[n + 1] = {((2.0 * k + 1.0) * x * p[n].value - k * p[n - 1].value) / (k + 1.0), p[n - 1].slope + (2.0 * k + 1.0) * p[n].value,
							p[n - 1].bend + (2.0 * k + 1.0) * p[n].slope};
			}
			return p;
		}

		struct Node
		{
			double x, y, share; // on the unit disc, and the part of the whole table it stands for
			std::array<Wave, TableModes::DEGREE + 1> across, along;
		};

		// Gauss in r^2, evenly spaced spokes: both exact for polynomials.
		const std::array<Node, NODES> &grid()
		{
			static const auto nodes = []
			{
				std::array<Node, NODES> all{};
				for (int i = 0; i < RINGS; ++i)
				{
					double x = std::cos(PI * (i + 0.75) / (RINGS + 0.5)), slope = 1.0;
					for (int step = 0; step < 12; ++step) // Newton on the Legendre polynomial of degree RINGS
					{
						double before = 1.0, now = x;
						for (int n = 2; n <= RINGS; ++n)
							before = std::exchange(now, ((2 * n - 1) * x * now - (n - 1) * before) / n);
						slope = RINGS * (x * now - before) / (x * x - 1.0);
						x -= now / slope;
					}
					const double r = std::sqrt(0.5 * (x + 1.0)), weight = 1.0 / ((1.0 - x * x) * slope * slope);
					for (int j = 0; j < SPOKES; ++j)
					{
						const double angle = 0.5 * PI * (j + 0.5) / SPOKES;
						const double px = r * std::cos(angle), py = r * std::sin(angle);
						all[static_cast<std::size_t>(i * SPOKES + j)] = {px, py, PI * weight / SPOKES, waves(px), waves(py)};
					}
				}
				return all;
			}();
			return nodes;
		}

		// (1 - x^2 - y^2)^e, its slopes and its bends.
		struct Rim
		{
			double value, x, y, xx, yy, xy;
			Rim(double px, double py, int e)
			{
				const double inside = 1.0 - px * px - py * py, once = e == 2 ? inside : 1.0;
				const double twice = 4.0 * e * (e - 1);
				value = once * inside;
				x = -2.0 * e * px * once;
				y = -2.0 * e * py * once;
				xx = twice * px * px - 2.0 * e * once;
				yy = twice * py * py - 2.0 * e * once;
				xy = twice * px * py;
			}
		};

		// One motion over the grid, in the units of the table.
		struct Motion
		{
			std::array<double, NODES> w, x, y, xx, yy, xy;
			std::array<double, SPOKES> turn; // of the rim, at the end of each spoke

			// (1 - r^2)^e P_i(x) P_j(y) on an ellipse of half axes a and b.
			Motion(int i, int j, int e, double a, double b)
			{
				for (std::size_t n = 0; n < NODES; ++n)
				{
					const auto &node = grid()[n];
					const auto &p = node.across[static_cast<std::size_t>(i)], &q = node.along[static_cast<std::size_t>(j)];
					const Rim g(node.x, node.y, e);
					w[n] = g.value * p.value * q.value;
					x[n] = (g.x * p.value + g.value * p.slope) * q.value / a;
					y[n] = (g.y * q.value + g.value * q.slope) * p.value / b;
					xx[n] = (g.xx * p.value + 2.0 * g.x * p.slope + g.value * p.bend) * q.value / (a * a);
					yy[n] = (g.yy * q.value + 2.0 * g.y * q.slope + g.value * q.bend) * p.value / (b * b);
					xy[n] = (g.xy * p.value * q.value + g.x * p.value * q.slope + g.y * p.slope * q.value + g.value * p.slope * q.slope) / (a * b);
				}
				for (std::size_t n = 0; n < SPOKES; ++n)
				{
					const double angle = 0.5 * PI * (static_cast<double>(n) + 0.5) / SPOKES, c = std::cos(angle), s = std::sin(angle);
					turn[n] = -2.0 * std::hypot(c / a, s / b) * waves(c)[static_cast<std::size_t>(i)].value * waves(s)[static_cast<std::size_t>(j)].value;
				}
			}
		};

		// What a spoke stands for along the rim (m).
		double rimShare(std::size_t spoke, double a, double b)
		{
			const double angle = 0.5 * PI * (static_cast<double>(spoke) + 0.5) / SPOKES;
			return 2.0 * PI / SPOKES * std::hypot(a * std::sin(angle), b * std::cos(angle));
		}
	}

	TableModes::TableModes(const TablePlate &plate)
		: halfAcross(plate.across), halfAlong(plate.along), plug(plate.plugArea)
	{
		for (bool across : {false, true})
			for (bool along : {false, true})
			{
				families.push_back(solve(plate, across, along));
				for (int mode = 0; mode < families.back().modes.count(); ++mode)
					found.push_back({static_cast<int>(families.size()) - 1, mode});
			}
		std::sort(found.begin(), found.end(), [this](const Place &a, const Place &b)
				  { return families[static_cast<std::size_t>(a.family)].modes.squared(a.mode) < families[static_cast<std::size_t>(b.family)].modes.squared(b.mode); });
	}

	TableModes::Family TableModes::solve(const TablePlate &plate, bool oddAcross, bool oddAlong) const
	{
		Family family{oddAcross, oddAlong, {}, {}, SymmetricModes(SquareMatrix(), SquareMatrix()), {}};
		for (int i = oddAcross; i <= DEGREE; i += 2)
			for (int j = oddAlong; i + j <= DEGREE; j += 2)
			{
				family.across.push_back(i);
				family.along.push_back(j);
			}
		const int motions = static_cast<int>(family.across.size());
		const double a = halfAcross, b = halfAlong;
		const bool arched = plate.curveAcross > 0.0 || plate.curveAlong > 0.0;
		std::vector<Motion> all, airy;
		for (std::size_t m = 0; m < family.across.size(); ++m)
		{
			all.emplace_back(family.across[m], family.along[m], 1, a, b);
			if (arched)
				airy.emplace_back(family.across[m], family.along[m], 2, a, b);
		}
		const bool piston = !oddAcross && !oddAlong; // the only family that squeezes the air of the bowl
		const bool hole = piston && plate.plugArea > 0.0;
		const int size = motions + (hole ? 1 : 0);
		SquareMatrix mass(size), stiffness(size), hidden(motions), link(motions);
		std::vector<double> flow(static_cast<std::size_t>(size));
		for (int i = 0; i < motions; ++i)
		{
			const auto &f = all[static_cast<std::size_t>(i)];
			for (int n = 0; n < NODES; ++n)
				flow[static_cast<std::size_t>(i)] += piston ? a * b * grid()[static_cast<std::size_t>(n)].share * f.w[static_cast<std::size_t>(n)] : 0.0;
			for (int j = 0; j <= i; ++j)
			{
				const auto &g = all[static_cast<std::size_t>(j)];
				double inertia = 0.0, elastic = 0.0;
				for (std::size_t n = 0; n < NODES; ++n)
				{
					const double share = a * b * grid()[n].share;
					inertia += share * f.w[n] * g.w[n];
					elastic += share * (plate.bendAcross * f.xx[n] * g.xx[n] + plate.bendAlong * f.yy[n] * g.yy[n] +
										plate.bendBoth * (f.xx[n] * g.yy[n] + f.yy[n] * g.xx[n]) + 4.0 * plate.twist * f.xy[n] * g.xy[n] +
										plate.tension * (f.x[n] * g.x[n] + f.y[n] * g.y[n]));
				}
				for (std::size_t n = 0; n < SPOKES; ++n)
					elastic += plate.wall * rimShare(n, a, b) * f.turn[n] * g.turn[n];
				mass(i, j) = mass(j, i) = plate.surfaceMass * inertia;
				stiffness(i, j) = stiffness(j, i) = elastic;
			}
			if (!arched)
				continue;
			const auto &h = airy[static_cast<std::size_t>(i)]; // it pulls h.yy across the strings and h.xx along them
			for (int j = 0; j < motions; ++j)
			{
				const auto &g = airy[static_cast<std::size_t>(j)], &w = all[static_cast<std::size_t>(j)];
				double stretched = 0.0, leaning = 0.0;
				for (std::size_t n = 0; n < NODES; ++n)
				{
					const double share = a * b * grid()[n].share;
					leaning += share * (plate.curveAcross * h.yy[n] + plate.curveAlong * h.xx[n]) * w.w[n];
					if (j <= i)
						stretched += share * (plate.stretchAcross * h.yy[n] * g.yy[n] + plate.stretchAlong * h.xx[n] * g.xx[n] -
											  plate.stretchBoth * (h.xx[n] * g.yy[n] + h.yy[n] * g.xx[n]) + plate.shear * h.xy[n] * g.xy[n]);
				}
				link(i, j) = leaning;
				if (j <= i)
					hidden(i, j) = hidden(j, i) = stretched;
			}
		}
		if (arched)
		{
			SquareMatrix table(motions);
			SymmetricModes::lean(table, hidden, link);
			for (int i = 0; i < motions; ++i)
				for (int j = 0; j < motions; ++j)
					stiffness(i, j) += table(i, j);
		}
		if (hole)
		{
			mass(motions, motions) = plate.plugMass;
			flow[static_cast<std::size_t>(motions)] = plate.plugArea;
		}
		if (piston)
			for (int i = 0; i < size; ++i)
				for (int j = 0; j < size; ++j)
					stiffness(i, j) += plate.airSpring * flow[static_cast<std::size_t>(i)] * flow[static_cast<std::size_t>(j)];

		family.modes = SymmetricModes(stiffness, mass);
		family.drawn.assign(static_cast<std::size_t>(size) * NODES, 0.0);
		for (int mode = 0; mode < size; ++mode)
			for (int m = 0; m < motions; ++m)
				for (std::size_t n = 0; n < NODES; ++n)
					family.drawn[static_cast<std::size_t>(mode) * NODES + n] += family.modes.part(mode, m) * all[static_cast<std::size_t>(m)].w[n];
		return family;
	}

	double TableModes::squared(int mode) const { return of(mode).modes.squared(found[static_cast<std::size_t>(mode)].mode); }

	double TableModes::at(int mode, double x, double y) const
	{
		x /= halfAcross;
		y /= halfAlong;
		if (x * x + y * y >= 1.0)
			return 0.0;
		const auto &family = of(mode);
		const auto across = waves(x), along = waves(y);
		double sum = 0.0;
		for (std::size_t m = 0; m < family.across.size(); ++m)
			sum += family.modes.part(found[static_cast<std::size_t>(mode)].mode, static_cast<int>(m)) *
				   across[static_cast<std::size_t>(family.across[m])].value * along[static_cast<std::size_t>(family.along[m])].value;
		return sum * Rim(x, y, 1).value;
	}

	std::vector<float> TableModes::draw(int modes, int side) const
	{
		modes = std::min(modes, count());
		const auto points = static_cast<std::size_t>(side * side);
		std::vector<float> all(static_cast<std::size_t>(modes) * points, 0.0f);
		const auto place = [side](int i) { return 2.0 * i / (side - 1.0) - 1.0; };
		for (int row = 0; row < side; ++row)
			for (int column = 0; column < side; ++column)
			{
				const double x = place(column), y = place(row);
				if (x * x + y * y >= 1.0)
					continue;
				const auto across = waves(x), along = waves(y);
				const double held = Rim(x, y, 1).value;
				for (int k = 0; k < modes; ++k)
				{
					const auto &family = of(k);
					double sum = 0.0;
					for (std::size_t m = 0; m < family.across.size(); ++m)
						sum += family.modes.part(found[static_cast<std::size_t>(k)].mode, static_cast<int>(m)) *
							   across[static_cast<std::size_t>(family.across[m])].value * along[static_cast<std::size_t>(family.along[m])].value;
					all[static_cast<std::size_t>(k) * points + static_cast<std::size_t>(row * side + column)] = static_cast<float>(sum * held);
				}
			}
		return all;
	}

	double TableModes::flow(int mode) const { return towards(mode, 0.0, 0.0); }

	double TableModes::towards(int mode, double kx, double ky) const
	{
		const auto &family = of(mode);
		const int row = found[static_cast<std::size_t>(mode)].mode;
		const auto swing = [](bool odd, double angle) { return odd ? std::sin(angle) : std::cos(angle); };
		double sum = 0.0;
		for (std::size_t n = 0; n < NODES; ++n)
		{
			const auto &node = grid()[n];
			sum += halfAcross * halfAlong * node.share * family.drawn[static_cast<std::size_t>(row) * NODES + n] *
				   swing(family.oddAcross, kx * halfAcross * node.x) * swing(family.oddAlong, ky * halfAlong * node.y);
		}
		const int motions = static_cast<int>(family.across.size());
		return family.modes.count() > motions ? sum + plug * family.modes.part(row, motions) : sum;
	}
}
