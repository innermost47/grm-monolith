// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/AirwayAcoustics.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/voice/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SQUARE_METRES = 1e-4; // per cm^2
		constexpr int HALVINGS = 60;
		constexpr double CEILING_HZ = 40000.0;
		constexpr int REFINEMENTS = 6;
		constexpr double NEAR = 0.05; // how narrow a bracket starts the quotient
		constexpr double SETTLED = 1e-4; // of a squared pulsation: what is left is its square
		constexpr double APART = 1e-6; // of each other: closer, two modes are the same one found twice

		double squareOf(double hz) { return 4.0 * PI * PI * hz * hz; }
	}

	AirwayAcoustics::AirwayAcoustics(const AirwayShape &shape) : step(shape.step), velum(shape.sealed ? AIRWAY_SECTIONS - 1.0 : shape.velum / shape.step - 0.5)
	{
		using namespace anatomy;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			area[i] = shape.area[i] * SQUARE_METRES;
			wall[i] = 2.0 * std::sqrt(PI * area[i]) * step * (1.0 + shape.folded[i]);
			compliance[i] = area[i] * step / (anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED);
			friction[i] = wall[i] / (area[i] * area[i]) * std::sqrt(0.5 * anatomy::AIR_DENSITY * AIR_VISCOSITY);
			heating[i] = wall[i] * HEAT_RATIO_EXCESS / (anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED) * std::sqrt(0.5 * THERMAL_DIFFUSION);
			stiffness[i] = wall[i] / WALL_MASS; // above their own resonance the walls are a mere mass
		}
		for (int i = 0; i + 1 < AIRWAY_SECTIONS; ++i)
			inertance[i] = 0.5 * anatomy::AIR_DENSITY * step * (1.0 / area[i] + 1.0 / area[i + 1]);
		// The air just outside the lips moves with them: the end correction of a piston in a wall, 8 r / 3 pi.
		const double opening = area[AIRWAY_SECTIONS - 1];
		inertance[AIRWAY_SECTIONS - 1] = anatomy::AIR_DENSITY * (0.5 * step + 8.0 * std::sqrt(opening / PI) / (3.0 * PI)) / opening;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			mobility[i] = shape.sealed && i == AIRWAY_SECTIONS - 1 ? 0.0 : 1.0 / inertance[i];
			link[i] = mobility[i] * mobility[i];
			stiffness[i] += (i > 0 ? mobility[i - 1] : 0.0) + mobility[i];
		}
		if (const auto &pockets = shape.pockets; pockets.open())
		{
			side.at = pockets.at;
			double before = 0.0;
			for (int j = 0; j < Branch::PARTS; ++j)
			{
				const double wide = pockets.area[j] * SQUARE_METRES, length = pockets.step;
				side.wall[j] = 2.0 * std::sqrt(PI * AirwayPockets::SIDES * wide) * length;
				side.compliance[j] = wide * length / (anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED);
				side.friction[j] = side.wall[j] / (wide * wide) * std::sqrt(0.5 * anatomy::AIR_DENSITY * AIR_VISCOSITY);
				side.heating[j] = side.wall[j] * HEAT_RATIO_EXCESS / (anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED) * std::sqrt(0.5 * THERMAL_DIFFUSION);
				const double half = 0.5 * length / wide;
				side.mobility[j] = 1.0 / (anatomy::AIR_DENSITY * (half + (j > 0 ? before : pockets.reach / (pockets.opening * SQUARE_METRES))));
				before = half;
			}
			for (int j = 0; j < Branch::PARTS; ++j)
				side.stiffness[j] = side.wall[j] / WALL_MASS + side.mobility[j] + (j + 1 < Branch::PARTS ? side.mobility[j + 1] : 0.0);
			stiffness[side.at] += side.mobility[0];
		}
	}

	int AirwayAcoustics::below(double square)
	{
		int negative = 0;
		double hanging = 0.0; // what the branch takes from the section it hangs on
		if (side.at >= 0)
			for (int j = Branch::PARTS - 1; j >= 0; --j)
			{
				side.pivot[j] = side.stiffness[j] - square * side.compliance[j] - hanging;
				if (side.pivot[j] == 0.0)
					side.pivot[j] = -1e-30;
				negative += side.pivot[j] < 0.0;
				hanging = side.mobility[j] * side.mobility[j] / side.pivot[j];
			}
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			pivot[i] = stiffness[i] - square * compliance[i];
			if (i > 0)
				pivot[i] -= link[i - 1] / pivot[i - 1];
			if (i == side.at)
				pivot[i] -= hanging;
			if (pivot[i] == 0.0)
				pivot[i] = -1e-30;
			negative += pivot[i] < 0.0;
		}
		return negative;
	}

	double AirwayAcoustics::shapeAt(double square, double (&pressure)[AIRWAY_SECTIONS])
	{
		below(square);
		pressure[AIRWAY_SECTIONS - 1] = 1.0;
		for (int i = AIRWAY_SECTIONS - 1; i > 0; --i)
			pressure[i - 1] = pressure[i] * mobility[i - 1] / pivot[i - 1];
		double energy = 0.0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			energy += compliance[i] * pressure[i] * pressure[i];
		if (side.at >= 0)
			for (int j = 0; j < Branch::PARTS; ++j)
			{
				side.pressure[j] = (j > 0 ? side.pressure[j - 1] : pressure[side.at]) * side.mobility[j] / side.pivot[j];
				energy += side.compliance[j] * side.pressure[j] * side.pressure[j];
			}
		const double scale = std::copysign(1.0 / std::sqrt(energy), pressure[0]);
		for (double &p : pressure)
			p *= scale;
		for (double &p : side.pressure)
			p *= scale;
		missed = std::abs(pivot[AIRWAY_SECTIONS - 1]) / std::sqrt(compliance[AIRWAY_SECTIONS - 1] * energy);
		return square + pivot[AIRWAY_SECTIONS - 1] / energy;
	}

	double AirwayAcoustics::search(int order, double (&pressure)[AIRWAY_SECTIONS])
	{
		double low = 0.0, high = squareOf(CEILING_HZ);
		for (int i = 0; i < HALVINGS; ++i)
		{
			const double middle = 0.5 * (low + high);
			(below(middle) > order ? high : low) = middle;
			// Close enough, the quotient goes there much faster; the count tells whether it went to the right one.
			if (high - low < NEAR * high)
				if (double square = middle; settle(square, pressure) && square > low && square < high && below(square * (1.0 - APART)) == order)
					return square;
		}
		shapeAt(low, pressure);
		return low;
	}

	bool AirwayAcoustics::settle(double &square, double (&pressure)[AIRWAY_SECTIONS])
	{
		for (int i = 0; i < REFINEMENTS; ++i)
		{
			const double next = shapeAt(square, pressure);
			square = next;
			if (missed < SETTLED * std::abs(square))
				return square > 0.0;
		}
		return false;
	}

	double AirwayAcoustics::decay(double w, const double (&pressure)[AIRWAY_SECTIONS]) const
	{
		using namespace anatomy;
		constexpr int LAST = AIRWAY_SECTIONS - 1;
		const double root = std::sqrt(w), rubbing = 0.5 * root / (w * w);
		const double yielding = WALL_RESISTANCE / (WALL_RESISTANCE * WALL_RESISTANCE + w * w * WALL_MASS * WALL_MASS);
		double lost = 0.0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			const double drop = (pressure[i] - (i < LAST ? pressure[i + 1] : 0.0)) * mobility[i];
			lost += rubbing * (friction[i] + (i < LAST ? friction[i + 1] : 0.0)) * drop * drop
				+ (heating[i] * root + wall[i] * yielding) * pressure[i] * pressure[i];
		}
		if (side.at >= 0)
			for (int j = 0; j < Branch::PARTS; ++j)
			{
				const double drop = ((j > 0 ? side.pressure[j - 1] : pressure[side.at]) - side.pressure[j]) * side.mobility[j];
				lost += rubbing * (side.friction[j] + (j > 0 ? side.friction[j - 1] : 0.0)) * drop * drop
					+ (side.heating[j] * root + side.wall[j] * yielding) * side.pressure[j] * side.pressure[j];
			}
		const double leaving = pressure[LAST] * mobility[LAST];
		return 0.5 * (lost + anatomy::AIR_DENSITY / (2.0 * PI * SOUND_SPEED) * leaving * leaving);
	}

	void AirwayAcoustics::record(AirwayModes &modes, int k, double square, const double (&pressure)[AIRWAY_SECTIONS]) const
	{
		const double w = std::sqrt(square);
		modes.hz[k] = w / (2.0 * PI);
		modes.decay[k] = decay(w, pressure);
		modes.glottis[k] = pressure[0];
		const double x = std::clamp(velum, 0.0, AIRWAY_SECTIONS - 1.0);
		const int at = std::min(static_cast<int>(x), AIRWAY_SECTIONS - 2);
		modes.velum[k] = pressure[at] + (x - at) * (pressure[at + 1] - pressure[at]);
		// The flow out of the lips accelerates as p / L; a metre away the pressure is rho / 4 pi times that.
		modes.radiated[k] = pressure[AIRWAY_SECTIONS - 1] * mobility[AIRWAY_SECTIONS - 1] * anatomy::AIR_DENSITY / (4.0 * PI);
	}

	AirwayModes AirwayAcoustics::solve(const AirwayShape &shape, int wanted)
	{
		AirwayAcoustics tube(shape);
		AirwayModes modes;
		modes.count = std::min(wanted, AIRWAY_MODES);
		for (int k = 0; k < modes.count; ++k)
		{
			double pressure[AIRWAY_SECTIONS];
			const double square = tube.search(k, pressure);
			tube.record(modes, k, square, pressure);
		}
		modes.end = shape.area[AIRWAY_SECTIONS - 1] * SQUARE_METRES;
		return modes;
	}

	void AirwayAcoustics::follow(const AirwayShape &shape, AirwayModes &modes)
	{
		modes.end = shape.area[AIRWAY_SECTIONS - 1] * SQUARE_METRES;
		AirwayAcoustics tube(shape);
		double last = 0.0;
		for (int k = 0; k < modes.count; ++k)
		{
			double pressure[AIRWAY_SECTIONS], square = squareOf(modes.hz[k]);
			if (!tube.settle(square, pressure) || !(square > last * (1.0 + APART)))
			{
				modes = solve(shape, modes.count);
				return;
			}
			last = square;
			tube.record(modes, k, square, pressure);
		}
		// All different, and as many as there are under the last: none was missed.
		if (tube.below(last * (1.0 + 1e-6)) != modes.count)
			modes = solve(shape, modes.count);
	}

	double AirwayAcoustics::resonance(const AirwayShape &shape, int order, double guess)
	{
		AirwayAcoustics tube(shape);
		double pressure[AIRWAY_SECTIONS];
		double square = squareOf(guess);
		if (!tube.settle(square, pressure) || tube.below(square * (1.0 - 1e-6)) != order || tube.below(square * (1.0 + 1e-6)) != order + 1)
			square = tube.search(order, pressure);
		return std::sqrt(square) / (2.0 * PI);
	}
}
