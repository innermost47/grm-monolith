// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/AirwayAcoustics.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/player/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SQUARE_METRES = 1e-4; // per cm^2
		constexpr int HALVINGS = 60;
		constexpr double CEILING_HZ = 40000.0;
	}

	AirwayAcoustics::AirwayAcoustics(const AirwayShape &shape) : step(shape.step)
	{
		using namespace anatomy;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			area[i] = shape.area[i] * SQUARE_METRES;
			wall[i] = 2.0 * std::sqrt(PI * area[i]) * step;
			compliance[i] = area[i] * step / (anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED);
			stiffness[i] = wall[i] / WALL_MASS; // above their own resonance the walls are a mere mass
		}
		for (int i = 0; i + 1 < AIRWAY_SECTIONS; ++i)
			inertance[i] = 0.5 * anatomy::AIR_DENSITY * step * (1.0 / area[i] + 1.0 / area[i + 1]);
		// The air just outside the lips moves with them: the end correction of a piston in a wall, 8 r / 3 pi.
		const double opening = area[AIRWAY_SECTIONS - 1];
		inertance[AIRWAY_SECTIONS - 1] = anatomy::AIR_DENSITY * (0.5 * step + 8.0 * std::sqrt(opening / PI) / (3.0 * PI)) / opening;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			stiffness[i] += (i > 0 ? 1.0 / inertance[i - 1] : 0.0) + 1.0 / inertance[i];
	}

	int AirwayAcoustics::below(double square)
	{
		int negative = 0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			pivot[i] = stiffness[i] - square * compliance[i];
			if (i > 0)
				pivot[i] -= 1.0 / (inertance[i - 1] * inertance[i - 1] * pivot[i - 1]);
			if (pivot[i] == 0.0)
				pivot[i] = -1e-30;
			negative += pivot[i] < 0.0;
		}
		return negative;
	}

	void AirwayAcoustics::shapeAt(double square, double (&pressure)[AIRWAY_SECTIONS])
	{
		below(square);
		pressure[AIRWAY_SECTIONS - 1] = 1.0;
		for (int i = AIRWAY_SECTIONS - 1; i > 0; --i)
			pressure[i - 1] = pressure[i] / (inertance[i - 1] * pivot[i - 1]);
		double energy = 0.0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			energy += compliance[i] * pressure[i] * pressure[i];
		const double scale = std::copysign(1.0 / std::sqrt(energy), pressure[0]);
		for (double &p : pressure)
			p *= scale;
	}

	double AirwayAcoustics::decay(double w, const double (&pressure)[AIRWAY_SECTIONS]) const
	{
		using namespace anatomy;
		const double stiffAir = anatomy::AIR_DENSITY * SOUND_SPEED * SOUND_SPEED;
		const auto friction = [&](int i) { return wall[i] / (area[i] * area[i]) * std::sqrt(0.5 * anatomy::AIR_DENSITY * AIR_VISCOSITY * w); };
		double lost = 0.0;
		for (int i = 0; i < AIRWAY_SECTIONS; ++i)
		{
			const bool last = i + 1 == AIRWAY_SECTIONS;
			const double flow = (pressure[i] - (last ? 0.0 : pressure[i + 1])) / (inertance[i] * w);
			const double rubbing = last ? 0.5 * friction(i) : 0.5 * (friction(i) + friction(i + 1));
			const double radiated = last ? anatomy::AIR_DENSITY * w * w / (2.0 * PI * SOUND_SPEED) : 0.0;
			const double heat = wall[i] * HEAT_RATIO_EXCESS / stiffAir * std::sqrt(0.5 * THERMAL_DIFFUSION * w);
			const double yielding = wall[i] * WALL_RESISTANCE / (WALL_RESISTANCE * WALL_RESISTANCE + w * w * WALL_MASS * WALL_MASS);
			lost += (rubbing + radiated) * flow * flow + (heat + yielding) * pressure[i] * pressure[i];
		}
		return 0.5 * lost;
	}

	AirwayModes AirwayAcoustics::solve(const AirwayShape &shape, int wanted)
	{
		AirwayAcoustics tube(shape);
		AirwayModes modes;
		modes.count = std::min(wanted, AIRWAY_MODES);
		const double ceiling = std::pow(2.0 * PI * CEILING_HZ, 2);
		for (int k = 0; k < modes.count; ++k)
		{
			double low = 0.0, high = ceiling;
			for (int i = 0; i < HALVINGS; ++i)
			{
				const double middle = 0.5 * (low + high);
				(tube.below(middle) > k ? high : low) = middle;
			}
			double pressure[AIRWAY_SECTIONS];
			const double w = std::sqrt(low);
			tube.shapeAt(low, pressure);
			modes.hz[k] = w / (2.0 * PI);
			modes.decay[k] = tube.decay(w, pressure);
			modes.glottis[k] = pressure[0];
			// The flow out of the lips accelerates as p / L; a metre away the pressure is rho / 4 pi times that.
			modes.radiated[k] = pressure[AIRWAY_SECTIONS - 1] / tube.inertance[AIRWAY_SECTIONS - 1] * anatomy::AIR_DENSITY / (4.0 * PI);
		}
		return modes;
	}
}
