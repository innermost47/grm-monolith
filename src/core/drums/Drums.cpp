// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/Drums.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/drums/HandConstants.hpp"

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
		return !playsStrokes(p) || padStroke(p.drum, p.pads, padOf(key)).plays();
	}

	int Drums::padOf(int key)
	{
		return key >= FIRST_PAD_KEY && key < FIRST_PAD_KEY + DRUM_PADS ? key - FIRST_PAD_KEY : keyOf(key);
	}

	int Drums::strokeOf(const DrumPads &pads, int index)
	{
		const int wanted = pads[static_cast<std::size_t>(index)].stroke;
		return wanted == DrumPad::SILENT ? -1 : keyOf(wanted == DrumPad::AS_BUILT ? index : wanted - 1);
	}

	std::string Drums::strokeId(int drum, const DrumPads &pads, int index) { return "stroke:" + std::to_string(drum) + "." + std::to_string(strokeOf(pads, index)); }

	DrumStroke Drums::padStroke(int drum, const DrumPads &pads, int index)
	{
		const auto &pad = pads[static_cast<std::size_t>(index)];
		const int which = strokeOf(pads, index);
		if (which < 0)
			return drums::REST;
		auto stroke = strokeAt(drum, which);
		stroke.brief = drums::BRIEFS[std::clamp(drum, 0, DrumCount - 1)][which];
		if (pad.place != 0.0)
			stroke.pos = std::clamp(stroke.pos + pad.place, 0.0, 1.0);
		stroke.force *= pad.force;
		stroke.swing = pad.force;
		stroke.hardness += pad.hardness * (pad.hardness > 0.0 ? 1.0 - stroke.hardness : stroke.hardness);
		stroke.gain = std::pow(10.0, pad.gain / DB_PER_AMPLITUDE_DECADE);
		return stroke;
	}

	double Drums::landing(const DrumStroke &stroke, double strikePoint)
	{
		return std::clamp(strikePoint + stroke.pos - drums::NEUTRAL, PARAM_POSITION_MIN, PARAM_POSITION_MAX);
	}

	double Drums::strikePoint(const DrumStroke &stroke, double landing) { return landing - stroke.pos + drums::NEUTRAL; }

	DrumStroke Drums::stroke(const BodyModuleParams &p, int key)
	{
		if (playsStrokes(p))
			return padStroke(p.drum, p.pads, padOf(key));
		return p.geom == GEOM_MEMBRANE ? openStroke(p.drum) : DrumStroke{};
	}

	DrumStroke Drums::openStroke(int drum) { return drum > DrumZones ? strokeAt(drum, drums::OPEN_STROKE[drum]) : DrumStroke{}; }

	bool Drums::struckByHand(const BodyModuleParams &p) { return p.geom == GEOM_MEMBRANE && p.exciter == ExciterStrike && p.stroke.hand != HandNone; }

	double Drums::handRest(const BodyModuleParams &p)
	{
		return struckByHand(p) ? hand::RESTING * hand::PARTS[p.stroke.hand].pads * p.stroke.palm / hand::FIRM_PALM : 0.0;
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
