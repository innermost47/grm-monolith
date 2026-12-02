// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/topologies/AirColumn.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double END_CORRECTION_FACTOR = 0.6133;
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

	double AirColumn::impedance(double radius)
	{
		return AIR_DENSITY * SPEED_OF_SOUND / (PI * radius * radius);
	}

	double AirColumn::mass(double radius, double length)
	{
		return AIR_DENSITY * PI * radius * radius * length;
	}
}
