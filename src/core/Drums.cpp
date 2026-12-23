// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Drums.h"
#include <algorithm>
#include <cmath>
#include "core/DrumConstants.hpp"
#include "core/HandConstants.hpp"

namespace instrument
{
	int Drums::keyOf(int semitone)
	{
		return (semitone % drums::STROKES + drums::STROKES) % drums::STROKES;
	}

	const DrumStroke &Drums::strokeAt(int drum, int semitone)
	{
		return drums::STROKE_TABLE[std::clamp(drum, 0, DrumCount - 1)][keyOf(semitone)];
	}

	bool Drums::playsStrokes(const BodyModuleParams &p)
	{
		return p.geom == GEOM_MEMBRANE && p.drum != DrumFree && !p.keytrack;
	}

	bool Drums::answers(const BodyModuleParams &p, int key)
	{
		return !playsStrokes(p) || strokeAt(p.drum, key).plays();
	}

	DrumStroke Drums::stroke(const BodyModuleParams &p, int key)
	{
		if (playsStrokes(p))
			return strokeAt(p.drum, key);
		if (p.geom == GEOM_MEMBRANE && p.drum > DrumZones)
			return strokeAt(p.drum, drums::OPEN_STROKE[p.drum]);
		return {};
	}

	namespace
	{
		bool struckByHand(const BodyModuleParams &p)
		{
			return p.geom == GEOM_MEMBRANE && p.exciter == ExciterStrike && p.stroke.hand != HandNone;
		}
	}

	HammerSpec Drums::hand(const BodyModuleParams &p, double firmness)
	{
		HammerSpec spec;
		if (!struckByHand(p))
			return spec;
		const auto &part = hand::PARTS[p.stroke.hand];
		spec.mass = part.mass;
		spec.memory = hand::RELAXING;
		spec.relaxation = 1.0 / hand::RELAX_RATE;
		spec.stiffness = part.pads * hand::SCALE / hand::GROWTH;
		spec.growth = hand::GROWTH * std::exp2(hand::FIRMNESS_OCTAVES * (firmness - drums::NEUTRAL));
		spec.lift = hand::LIFT;
		return spec;
	}

	double Drums::handSpeed(const BodyModuleParams &p, double velocity)
	{
		return struckByHand(p) ? hand::SPEED * p.stroke.force * p.force / drums::HEADS[p.drum].force * velocity : 0.0;
	}

	double Drums::handLevel(const BodyModuleParams &p)
	{
		return drums::HEADS[p.drum].level;
	}

	bool Drums::rests(const DrumStroke &stroke, bool held, double seconds)
	{
		return (stroke.palm > 0.0 || stroke.finger >= 0.0) && (held || seconds < drums::REST_SECONDS);
	}

	bool Drums::bending(const DrumStroke &stroke, double seconds)
	{
		return stroke.bend != 0.0 && seconds < drums::BEND_SETTLED * stroke.bendSeconds;
	}

	double Drums::bend(const DrumStroke &stroke, double seconds)
	{
		return bending(stroke, seconds) ? stroke.bend * (1.0 - std::exp(-seconds / stroke.bendSeconds)) : stroke.bend;
	}

	double Drums::radius(const BodyModuleParams &p)
	{
		return p.geom == GEOM_MEMBRANE && p.drum > DrumZones ? 0.5 * p.size : 0.0;
	}

	double Drums::patch(const BodyModuleParams &p)
	{
		return struckByHand(p) ? 2.0 * hand::PARTS[p.stroke.hand].radius / p.size : 0.0;
	}
}
