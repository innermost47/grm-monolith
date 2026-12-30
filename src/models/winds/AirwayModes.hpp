// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	constexpr int AIRWAY_MODES = 14;

	// The resonances of an airway, as the glottis and the listener meet them. A flow U (m^3/s) entering at the glottis
	// drives each one: b'' + 2 decay b' + w^2 b = glottis U. The pressure at the glottis is the sum of glottis b' (Pa).
	struct AirwayModes
	{
		int count = 0;
		double hz[AIRWAY_MODES] = {};
		double decay[AIRWAY_MODES] = {};	// 1/s
		double glottis[AIRWAY_MODES] = {};	// sqrt(Pa / m^3)
		double velum[AIRWAY_MODES] = {};	// the same at the second door: the soft palate, or the lips of a sealed mouth
		double radiated[AIRWAY_MODES] = {}; // times b', the pressure one metre in front of the lips
		double end = 0.0; // m^2, of its open end

		// Between this airway and one of nearly the same shape.
		AirwayModes towards(const AirwayModes &other, double share) const
		{
			AirwayModes between = *this;
			const auto blend = [share](double &a, double b) { a += share * (b - a); };
			for (int k = 0; k < count; ++k)
			{
				blend(between.hz[k], other.hz[k]);
				blend(between.decay[k], other.decay[k]);
				blend(between.glottis[k], other.glottis[k]);
				blend(between.velum[k], other.velum[k]);
				blend(between.radiated[k], other.radiated[k]);
			}
			blend(between.end, other.end);
			return between;
		}
	};
}
