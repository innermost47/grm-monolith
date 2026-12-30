// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/AirColumn.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double END_CORRECTION_FACTOR = 0.6133;
		constexpr double WIDE_BELL = 1.5; // past ka = 1 nearly nothing comes back
		constexpr double WALL_LOSS_COEFFICIENT = 2.95e-5;
	}

	double AirColumn::endCorrection(double radius)
	{
		return END_CORRECTION_FACTOR * radius;
	}

	double AirColumn::wallDecay(double frequency, double radius)
	{
		return WALL_LOSS_COEFFICIENT * std::sqrt(frequency) / radius * SPEED_OF_SOUND;
	}

	double AirColumn::bellDecay(double frequency, double radius, double length)
	{
		const double ka = 2.0 * PI * frequency / SPEED_OF_SOUND * radius;
		return std::min(0.5 * ka * ka, WIDE_BELL) * SPEED_OF_SOUND / (2.0 * length);
	}

	int AirColumn::modes(const BodyModuleParams &p)
	{
		return p.exciter == ExciterLips && isAirColumn(p.geom) ? LIPS_BORE_MODES : MODES_PER_MODULE;
	}

	double AirColumn::decay(const BodyModuleParams &p, double frequency, double length)
	{
		return wallDecay(frequency, p.thickness) + (p.exciter == ExciterLips ? bellDecay(frequency, p.thickness, length) : 0.0);
	}

	double AirColumn::impedance(double radius)
	{
		return AIR_DENSITY * SPEED_OF_SOUND * PI * radius * radius;
	}

	double AirColumn::mass(double radius, double length)
	{
		return AIR_DENSITY * PI * radius * radius * length;
	}
}
