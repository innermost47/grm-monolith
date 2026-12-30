// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/topologies/OpenTubeTopology.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/bodies/topologies/AirColumn.h"

namespace instrument
{
	// f_1 = c / (2 (L + 2 * end correction))  (Fletcher & Rossing, §8.3)
	double OpenTubeTopology::fundamental(const BodyModuleParams &p) const
	{
		return SPEED_OF_SOUND / (2.0 * (p.size + 2.0 * AirColumn::endCorrection(p.thickness)));
	}

	double OpenTubeTopology::impedance(const BodyModuleParams &p) const
	{
		return AirColumn::impedance(p.thickness);
	}

	// All harmonics; acoustic velocity is maximal at the open ends, where the jet drives and the sound radiates.
	double OpenTubeTopology::computeModes(const BodyModuleParams &p, double f0, ModeBuffer &modes) const
	{
		const double length = SPEED_OF_SOUND / (2.0 * f0); // from one node of pressure to the other
		const auto *flute = Flutes::of(p);
		// Past an octave or two the holes open above the film: it stays in the middle of what still sounds.
		const double film = flute != nullptr && flute->membraneAt > 0.0
			? std::min((flute->membraneAt + AirColumn::endCorrection(p.thickness)) / length, 0.5) : 0.0;
		for (int n = 1; n <= AirColumn::modes(p); ++n)
		{
			const double f = n * f0;
			if (f >= modes.upperHz)
				break;
			modes.push({f, SQRT2 * std::cos(n * PI * p.pos), SQRT2 * std::cos(n * PI * p.pickup), AirColumn::decay(p, f, length),
				SQRT2 * n * PI / length * std::sin(n * PI * film)});
		}
		return AirColumn::mass(p.thickness, length);
	}

	// An organ rank: the bore follows Toepfer's normal scale, the length gives what the law asks.
	ScalingLaw OpenTubeTopology::scaling() const
	{
		ScalingLaw law;
		law.thickness = DimensionScaling::scaled(SCALING_TUBE_BORE_EXPONENT, SCALING_TUBE_BORE_SPREAD);
		return law;
	}
}
