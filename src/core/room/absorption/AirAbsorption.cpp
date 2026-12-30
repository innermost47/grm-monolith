// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/absorption/AirAbsorption.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	double AirAbsorption::decibelsPerMetre(double f)
	{
		const double t = AIR_TEMPERATURE_K / AIR_REFERENCE_TEMPERATURE_K;
		const double p = AIR_PRESSURE_KPA / AIR_REFERENCE_PRESSURE_KPA;
		const double saturation = AIR_REFERENCE_PRESSURE_KPA *
								  std::pow(10.0, AIR_SATURATION_A * std::pow(AIR_TRIPLE_POINT_K / AIR_TEMPERATURE_K, AIR_SATURATION_EXPONENT) + AIR_SATURATION_B);
		const double h = AIR_RELATIVE_HUMIDITY * saturation / AIR_PRESSURE_KPA; // molar concentration of water vapour, %

		const double oxygen = p * (AIR_OXYGEN_BASE + AIR_OXYGEN_SCALE * h * (AIR_OXYGEN_NUM + h) / (AIR_OXYGEN_DEN + h));
		const double nitrogen = p * std::pow(t, -0.5) *
								(AIR_NITROGEN_BASE + AIR_NITROGEN_SCALE * h * std::exp(AIR_NITROGEN_EXPONENT * (std::pow(t, -1.0 / 3.0) - 1.0)));

		const double z = AIR_NITROGEN_STRENGTH * std::exp(-AIR_NITROGEN_TEMPERATURE / AIR_TEMPERATURE_K) / (nitrogen + f * f / nitrogen);
		const double y = std::pow(t, -2.5) * (AIR_OXYGEN_STRENGTH * std::exp(-AIR_OXYGEN_TEMPERATURE / AIR_TEMPERATURE_K) / (oxygen + f * f / oxygen) + z);
		return AIR_DB_PER_NEPER * f * f * (AIR_CLASSICAL / p * std::sqrt(t) + y);
	}

	double AirAbsorption::intensityCoefficient(double frequency)
	{
		return decibelsPerMetre(frequency) / DB_PER_INTENSITY_NEPER;
	}
}
