// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/Flutes.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/winds/BreathHand.h"
#include "core/winds/FluteConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/AirColumn.h"

namespace instrument
{
	bool Flutes::is(int geom, int exciter, int flute)
	{
		const bool pipe = geom == GEOM_OPEN_TUBE || geom == GEOM_CLOSED_TUBE;
		return pipe && exciter == ExciterBlow && flute > FluteFree && flute < FluteCount;
	}

	double Flutes::leap(const BodyModuleParams &params, double velocity)
	{
		const double share = params.blow.leap, from = 1.0 - share, least = flutes::LEAPS_FROM[params.geom == GEOM_CLOSED_TUBE], most = flutes::LEAPS_TO[params.geom == GEOM_CLOSED_TUBE];
		if (share <= 0.0 || velocity < from)
			return 0.0;
		return least + (most - least) * (std::min(velocity, 1.0) - from) / share;
	}

	double Flutes::aimed(const BodyModuleParams &params, const HandControls &hand, double velocity)
	{
		return leap(params, velocity) * BreathHand::kept(onBreath(params, hand)) * BreathHand::let(hand);
	}

	double Flutes::calmed(const BodyModuleParams &params, const HandControls &hand, double velocity) { return BreathHand::calmed(onBreath(params, hand), velocity); }

	HandControls Flutes::onBreath(const BodyModuleParams &params, HandControls hand)
	{
		if (!params.blow.wheelBlows)
			hand.vibrato = hand.swept = 0.0;
		return hand;
	}

	double Flutes::push(const BodyModuleParams &params, const HandControls &hand, double velocity)
	{
		return 1.0 + flutes::HARDEST_BREATH * BreathHand::pushed(onBreath(params, hand), aimed(params, hand, velocity));
	}

	double Flutes::opening(const BodyModuleParams &params, const HandControls &hand, double velocity)
	{
		const auto &blow = params.blow;
		const double lips = std::clamp(blow.lips + (blow.wheelOpens ? 0.5 * hand.wheel : 0.0), 0.0, 1.0);
		// Half of a breath controller is the breath the note asks for. Under it the lips close and the jet keeps its speed: a player holds
		// the pressure to the note and makes it softer with the opening (Fletcher, 1975).
		const double blown = BreathHand::let(hand);
		// Whoever aims at a harmonic narrows the lips as the jet speeds up: it is higher before it is louder (estimate).
		return blown * blown / (1.0 + flutes::HARDEST_BREATH * aimed(params, hand, velocity)) * std::exp2(flutes::LIP_OCTAVES * (2.0 * lips - 1.0)) * calmed(params, hand, velocity);
	}

	double Flutes::periods(double hardness)
	{
		const double overblow = std::clamp(2.0 * hardness - 1.0, 0.0, 1.0);
		return JET_DELAY_PERIODS_LOW + (JET_DELAY_PERIODS_HIGH - JET_DELAY_PERIODS_LOW) * overblow;
	}

	double Flutes::jetSpeed(const JetDesign &jet, double hz, double periods) { return jet.length * hz / (flutes::CONVECTION * periods); }

	// The chest is asked for the pressure of the note, the lips for the rest.
	AirAsked Flutes::air(const JetDesign &jet, double speed, double push, double opening, double velocity)
	{
		return {0.5 * AIR_DENSITY * speed * speed, speed * push * jet.height * breath::LIP_WIDTH * opening * std::clamp(velocity, 0.0, 1.0)};
	}

	double Flutes::ownNote(const BodyModuleParams &params)
	{
		const int openEnds = params.geom == GEOM_OPEN_TUBE ? 2 : 1;
		return SPEED_OF_SOUND / ((openEnds == 2 ? 2.0 : 4.0) * (params.size + openEnds * AirColumn::endCorrection(params.thickness)));
	}

	int Flutes::harmonic(const BodyModuleParams &params, double hz)
	{
		const int step = params.geom == GEOM_OPEN_TUBE ? 1 : 2;
		const double times = std::max(1.0, hz / ownNote(params));
		const int below = 1 + step * static_cast<int>((times - 1.0) / step), above = below + step;
		return times * times < static_cast<double>(below) * above ? below : above; // the ear counts in ratios
	}

	FluteFingers Flutes::fingers(const BodyModuleParams &params)
	{
		FluteFingers now;
		now.there = is(params) && params.keytrack;
		if (!now.there)
			return now;
		now.natural = natural(params);
		now.holes = !now.natural && !separatePipes(params);
		now.stopped = params.geom == GEOM_CLOSED_TUBE;
		now.lowest = Tuning::noteOf(ownNote(params));
		return now;
	}

	double Flutes::length(const FluteSpec &spec)
	{
		const int openEnds = spec.geom == GEOM_OPEN_TUBE ? 2 : 1;
		return SPEED_OF_SOUND / ((openEnds == 2 ? 2.0 : 4.0) * Tuning::noteFrequency(spec.lowest)) - openEnds * AirColumn::endCorrection(spec.bore);
	}

	ScalingLaw Flutes::scaling(const BodyModuleParams &params, ScalingLaw law)
	{
		law.thickness = params.jet.pipes ? DimensionScaling::scaled(flutes::PIPE_EXPONENT, SCALING_TUBE_BORE_SPREAD) : DimensionScaling::pinned();
		// Past the top of its range, a pipe must stay slimmer than its wave.
		law.thickness.ceiling = flutes::WIDEST_BORE * SPEED_OF_SOUND;
		return law;
	}
}
