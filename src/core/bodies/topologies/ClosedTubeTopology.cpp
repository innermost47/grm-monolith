// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/ClosedTubeTopology.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/bodies/topologies/AirColumn.h"

namespace instrument
{
	// f_1 = c / (4 (L + end correction))  (Fletcher & Rossing, §8.3)
	double ClosedTubeTopology::fundamental(const BodyModuleParams &p) const
	{
		return SPEED_OF_SOUND / (4.0 * (p.size + AirColumn::endCorrection(p.thickness)));
	}

	double ClosedTubeTopology::impedance(const BodyModuleParams &p) const
	{
		return AirColumn::impedance(p.thickness);
	}

	// Odd harmonics only. The reed drives the pressure, maximal at the closed end (x = 0);
	// the sound is heard from the acoustic velocity, maximal at the open end (x = 1).
	double ClosedTubeTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		for (int n = 1; n <= AirColumn::modes(p); ++n)
		{
			const double k = (2.0 * n - 1.0) * PI / 2.0;
			const double f = (2.0 * n - 1.0) * f0;
			if (f >= modes.upperHz)
				break;
			modes.push({f, SQRT2 * std::cos(k * p.pos), SQRT2 * std::sin(k * p.pickup) * AirColumn::radiated(p, f), AirColumn::decay(p, f, SPEED_OF_SOUND / (4.0 * f0))});
		}
		return AirColumn::mass(p.thickness, SPEED_OF_SOUND / (4.0 * f0));
	}

	// An organ rank: the bore follows Toepfer's normal scale, the length gives what the law asks.
	ScalingLaw ClosedTubeTopology::scaling() const
	{
		ScalingLaw law;
		law.thickness = DimensionScaling::scaled(SCALING_TUBE_BORE_EXPONENT, SCALING_TUBE_BORE_SPREAD);
		return law;
	}
}
