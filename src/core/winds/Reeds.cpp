// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/Reeds.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include "core/bodies/topologies/AirColumn.h"
#include "core/bodies/topologies/ConeTopology.h"
#include "core/engine/CoreConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathHand.h"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"

namespace instrument
{
	bool Reeds::is(int geom, int exciter, int reed)
	{
		return (geom == GEOM_CLOSED_TUBE || geom == GEOM_CONE) && exciter == ExciterReed && reed > ReedPlain && reed < ReedCount;
	}

	double Reeds::length(const ReedSpec &spec)
	{
		const double hz = Tuning::noteFrequency(spec.lowest);
		return (spec.geom == GEOM_CONE ? (1.0 - taper(spec)) * SPEED_OF_SOUND / (2.0 * hz) : SPEED_OF_SOUND / (4.0 * hz)) - AirColumn::endCorrection(spec.bore);
	}

	ScalingLaw Reeds::scaling(const BodyModuleParams &params, ScalingLaw law)
	{
		law.thickness = params.geom == GEOM_CONE ? DimensionScaling::scaled(-1.0, SCALING_CONE_BORE_SPREAD) : DimensionScaling::pinned();
		if (params.geom == GEOM_CLOSED_TUBE)
			law.thickness.ceiling = flutes::WIDEST_BORE * SPEED_OF_SOUND; // past the top of its range, a pipe must stay slimmer than its wave
		return law;
	}

	void Reeds::seat(const BodyModuleParams &knobs, BodyModuleParams &note)
	{
		if (note.geom == GEOM_CONE && is(note) && note.thickness > 0.0)
			note.shape = ConeTopology::shapeOf(seated(knobs, knobs.thickness / note.thickness));
	}

	double Reeds::seated(const BodyModuleParams &knobs, double shorter)
	{
		const double open = ConeTopology::taper(knobs);
		return std::min(open * shorter, std::max(open, reeds::WIDEST_TAPER));
	}

	ReedDesign Reeds::held(const BodyModuleParams &params, double hz, double bite)
	{
		ReedDesign reed = params.reed;
		const double harder = 2.0 * params.hardness - 1.0 + bite;
		reed.opening *= std::exp2(-reeds::BITE_OCTAVES * harder);
		const double stiff = reed.resonance * std::exp2(reeds::BITE_STIFFENS * harder);
		reed.resonance = std::pow(std::pow(stiff, reeds::PINCH_BEND) + std::pow(reeds::PINCHED * hz, reeds::PINCH_BEND), 1.0 / reeds::PINCH_BEND);
		return reed;
	}

	double Reeds::bite(const BodyModuleParams &params, const HandControls &hand)
	{
		return params.blow.wheelOpens ? reeds::WHEEL_BITE * hand.wheel : 0.0;
	}

	double Reeds::freed(const BodyModuleParams &params, const HandControls &hand)
	{
		return params.blow.wheelFrees && is(params) ? std::clamp(hand.vibrato, 0.0, 1.0) : 0.0;
	}

	double Reeds::room(double freed) { return std::exp2(reeds::WHEEL_FREES * freed); }

	double Reeds::pull(const BodyModuleParams &params, double hz)
	{
		const auto reed = held(params, hz);
		const double x = hz / reed.resonance;
		const std::complex<double> follows = 1.0 / std::complex<double>(1.0 - x * x, x / reed.ring);
		const double lag = -reed.opening * std::sqrt(reeds::USUAL) * follows.imag();
		double ratio = 1.0 - 2.0 / PI * std::atan(lag);
		if (params.geom == GEOM_CONE)
		{
			const double seen = std::sin(PI * seated(params, hz / ConeTopology().fundamental(params)));
			ratio = 1.0 - std::atan(lag * seen * seen) / PI;
		}
		return SEMITONES_PER_OCTAVE * std::log2(ratio);
	}

	AirAsked Reeds::air(double effort)
	{
		const auto between = [effort](const double (&ends)[2]) { return ends[0] + (ends[1] - ends[0]) * effort; };
		return {between(breath::REED_PRESSURE), between(breath::REED_FLOW)};
	}

	double Reeds::effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity)
	{
		HandControls blown = hand;
		if (!params.blow.wheelBlows)
			blown.vibrato = blown.swept = 0.0;
		return BreathHand::pushed(blown, struck * BreathHand::calmed(blown, velocity)) * BreathHand::let(blown);
	}
}
