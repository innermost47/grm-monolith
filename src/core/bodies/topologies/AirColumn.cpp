// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/AirColumn.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/Reeds.h"

namespace instrument
{
	namespace
	{
		constexpr double END_CORRECTION_FACTOR = 0.6133;
		constexpr double WIDE_BELL = 1.5; // past ka = 1 nearly nothing comes back
		constexpr double HALF_LOST = 0.69, HOLES_SLOPE = 4.0; // of a wave, there and back, at the cutoff; how it goes on (estimate)
		constexpr double OUTSIDE = 3.0; // brings a reed heard from outside back to the level of the others
		constexpr double WALL_LOSS_COEFFICIENT = 2.95e-5;

		// Whether the sound that leaves by its end is counted: what blows it hears far more than its first resonances.
		bool rings(const BodyModuleParams &p) { return (p.exciter == ExciterLips && isAirColumn(p.geom)) || Reeds::is(p); }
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

	double AirColumn::holesDecay(double frequency, double cutoff, double length)
	{
		return std::min(HALF_LOST * std::pow(frequency / cutoff, HOLES_SLOPE), WIDE_BELL) * SPEED_OF_SOUND / (2.0 * length);
	}

	double AirColumn::radiated(const BodyModuleParams &p, double frequency)
	{
		return Reeds::is(p) ? OUTSIDE * frequency / std::hypot(frequency, p.reed.cutoff) : 1.0;
	}

	int AirColumn::modes(const BodyModuleParams &p)
	{
		return rings(p) ? LIPS_BORE_MODES : MODES_PER_MODULE;
	}

	double AirColumn::decay(const BodyModuleParams &p, double frequency, double length)
	{
		return wallDecay(frequency, p.thickness) + (rings(p) ? bellDecay(frequency, p.thickness, length) : 0.0) + (Reeds::is(p) ? holesDecay(frequency, p.reed.cutoff, length) : 0.0);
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
