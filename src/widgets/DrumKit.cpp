// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrumKit.h"
#include <cmath>
#include <cstring>
#include "../PluginProcessor.h"
#include "../core/Drums.h"
#include "../core/ModulePower.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/DrumId.hpp"
#include "../models/ModuleGeom.hpp"

using instrument::Drums;
using instrument::ParameterRegistry;

DrumKit::DrumKit(UiContext &context, int m) : names(context.processor.instrumentNames()), module(m)
{
	const juce::String prefix(ParameterRegistry::modulePrefix(module));
	const auto find = [&](const juce::String &suffix) { return context.state.getRawParameterValue(prefix + suffix); };
	geom = find("geom");
	drumId = find("drum");
	keytrack = find("keytrack");
	strikePoint = find("pos");
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
	{
		const auto of = [&](const char *what) { return find(ParameterRegistry::padId(pad, what)); };
		knobs[static_cast<std::size_t>(pad)] = {of(instrument::PAD_STROKE_ID), of(instrument::PAD_PLACE_ID), of(instrument::PAD_FORCE_ID),
			of(instrument::PAD_HARDNESS_ID), of(instrument::PAD_GAIN_ID)};
	}
}

int DrumKit::drum() const
{
	return juce::roundToInt(geom->load()) == instrument::GEOM_MEMBRANE ? juce::roundToInt(drumId->load()) : static_cast<int>(instrument::DrumFree);
}

bool DrumKit::plays() const { return drum() != instrument::DrumFree && keytrack->load() < 0.5f; }

instrument::DrumPads DrumKit::pads() const
{
	instrument::DrumPads found;
	for (std::size_t i = 0; i < found.size(); ++i)
		found[i] = {juce::roundToInt(knobs[i].stroke->load()), knobs[i].place->load(), knobs[i].force->load(), knobs[i].hardness->load(), knobs[i].gain->load()};
	return found;
}

instrument::DrumStroke DrumKit::stroke(int pad) const { return Drums::padStroke(drum(), pads(), pad); }

juce::String DrumKit::strokeId(int pad) const { return Drums::strokeId(drum(), pads(), pad); }
juce::String DrumKit::given(int pad) const { return names.givenPad(module, pad, strokeId(pad)); }

juce::String DrumKit::nameOf(int pad) const
{
	const auto one = stroke(pad);
	const auto name = one.plays() ? given(pad) : juce::String();
	return name.isNotEmpty() ? name : juce::String(one.name);
}

juce::String DrumKit::labelOf(int pad) const
{
	const auto one = stroke(pad);
	const auto name = one.plays() ? given(pad) : juce::String();
	return name.isNotEmpty() ? name : juce::String(one.brief);
}

double DrumKit::landing(int pad) const { return Drums::landing(stroke(pad), strikePoint->load()); }

int DrumKit::padAt(double place) const
{
	int found = -1;
	double best = 0.0;
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		if (stroke(pad).plays())
			if (const double far = std::abs(landing(pad) - place); found < 0 || far < best)
			{
				best = far;
				found = pad;
			}
	return found;
}

float DrumKit::zoneAt(int pad, double place) const
{
	using namespace instrument;
	const double point = Drums::strikePoint(pad >= 0 ? stroke(pad) : Drums::openStroke(drum()), place);
	return static_cast<float>(juce::jlimit(0.0, 1.0, (point - PARAM_POSITION_MIN) / (PARAM_POSITION_MAX - PARAM_POSITION_MIN)));
}

int DrumKit::nextPad(int pad, int way) const
{
	const int id = drum();
	const auto all = pads();
	for (int next = pad + way; next >= 0 && next < instrument::DRUM_PADS; next += way)
		if (Drums::padStroke(id, all, next).plays())
			return next;
	return pad;
}

int DrumKit::playing(int note) const
{
	const int pad = Drums::padOf(note);
	return stroke(pad).plays() ? note : keyOf(stroke(0).plays() ? 0 : nextPad(0, 1));
}

unsigned long long DrumKit::sign(bool head, unsigned pads) const
{
	unsigned long long sum = 1469598103934665603ull;
	const auto add = [&sum](Value value)
	{
		unsigned bits = 0;
		const float now = value->load();
		std::memcpy(&bits, &now, sizeof bits);
		sum = (sum ^ bits) * 1099511628211ull;
	};
	if (head)
		for (const auto value : {geom, drumId, keytrack, strikePoint})
			add(value);
	for (std::size_t pad = 0; pad < knobs.size(); ++pad)
		if (pads >> pad & 1u)
			for (const auto value : {knobs[pad].stroke, knobs[pad].place, knobs[pad].force, knobs[pad].hardness, knobs[pad].gain})
				add(value);
	return sum;
}

unsigned long long DrumKit::signature() const { return sign(true, ~0u) ^ static_cast<unsigned long long>(names.version()); }
unsigned long long DrumKit::signature(int pad) const { return sign(false, 1u << pad); }
unsigned long long DrumKit::signatureBut(int pad) const { return sign(true, ~(1u << pad)); }
