// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrumKit.h"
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
	power = find(instrument::power::ID);
	for (int pad = 0; pad < instrument::DRUM_PADS; ++pad)
		knobs[static_cast<std::size_t>(pad)] = {find(ParameterRegistry::padId(pad, instrument::PAD_STROKE_ID)),
			find(ParameterRegistry::padId(pad, instrument::PAD_PLACE_ID)), find(ParameterRegistry::padId(pad, instrument::PAD_FORCE_ID))};
}

int DrumKit::drum() const
{
	return juce::roundToInt(geom->load()) == instrument::GEOM_MEMBRANE && power->load() >= 0.5f ? juce::roundToInt(drumId->load()) : static_cast<int>(instrument::DrumFree);
}

bool DrumKit::plays() const { return drum() != instrument::DrumFree && keytrack->load() < 0.5f; }

instrument::DrumPads DrumKit::pads() const
{
	instrument::DrumPads found;
	for (std::size_t i = 0; i < found.size(); ++i)
		found[i] = {juce::roundToInt(knobs[i].stroke->load()), knobs[i].place->load(), knobs[i].force->load()};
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
		for (const auto value : {geom, drumId, keytrack, strikePoint, power})
			add(value);
	for (std::size_t pad = 0; pad < knobs.size(); ++pad)
		if (pads >> pad & 1u)
			for (const auto value : {knobs[pad].stroke, knobs[pad].place, knobs[pad].force})
				add(value);
	return sum;
}

unsigned long long DrumKit::signature() const { return sign(true, ~0u) ^ static_cast<unsigned long long>(names.version()); }
unsigned long long DrumKit::signature(int pad) const { return sign(false, 1u << pad); }
unsigned long long DrumKit::signatureBut(int pad) const { return sign(true, ~(1u << pad)); }
