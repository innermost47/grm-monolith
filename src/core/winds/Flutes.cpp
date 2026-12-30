// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/Flutes.h"
#include "core/engine/CoreConstants.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/AirColumn.h"

namespace instrument
{
	const FluteSpec *Flutes::of(int geom, int exciter, int flute)
	{
		const bool pipe = geom == GEOM_OPEN_TUBE || geom == GEOM_CLOSED_TUBE;
		return pipe && exciter == ExciterBlow && flute > FluteFree && flute < FluteCount ? &flutes::SPECS[flute] : nullptr;
	}

	double Flutes::length(const FluteSpec &spec)
	{
		const int openEnds = spec.geom == GEOM_OPEN_TUBE ? 2 : 1;
		return SPEED_OF_SOUND / ((openEnds == 2 ? 2.0 : 4.0) * Tuning::noteFrequency(spec.lowest)) - openEnds * AirColumn::endCorrection(spec.bore);
	}

	ScalingLaw Flutes::scaling(const FluteSpec &spec, ScalingLaw law)
	{
		law.thickness = spec.boreExponent == 0.0 ? DimensionScaling::pinned() : DimensionScaling::scaled(spec.boreExponent, SCALING_TUBE_BORE_SPREAD);
		// Past the top of its range, a pipe must stay slimmer than its wave.
		law.thickness.ceiling = flutes::WIDEST_BORE * SPEED_OF_SOUND;
		return law;
	}
}
