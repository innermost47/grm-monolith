// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModulePlace.h"
#include <cmath>
#include "PluginProcessor.h"
#include "core/room/DirectPathDesign.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/RoomGeometry.h"

namespace
{
	constexpr double CLOSEST = instrument::ROOM_SOURCE_DISTANCE_MIN;
	float read(const juce::RangedAudioParameter &p) { return p.convertFrom0to1(p.getValue()); }
	void write(juce::RangedAudioParameter &p, double value) { p.setValueNotifyingHost(p.convertTo0to1(static_cast<float>(value))); }
}

double ModulePlace::stretched(double metres) { return std::log1p(metres / CLOSEST); }
double ModulePlace::metresOf(double stretch) { return CLOSEST * std::expm1(stretch); }

ModulePlace::ModulePlace(UiContext &context, int m)
	: ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), pan(*context.state.getParameter(prefix + "pan")), distance(*context.state.getParameter(prefix + "distance")) {}

double ModulePlace::metres() const
{
	return instrument::DirectPathDesign::distance(instrument::RoomGeometry(ui.state.getRawParameterValue("coup_room")->load()), read(distance), read(pan));
}

double ModulePlace::azimuth() const { return instrument::DirectPathDesign::azimuth(read(pan)); }
double ModulePlace::wall() const { return instrument::RoomGeometry(ui.state.getRawParameterValue("coup_room")->load()).sourceDistanceLimit(azimuth()); }

void ModulePlace::begin()
{
	ui.processor.edits().beginSound();
	pan.beginChangeGesture();
	distance.beginChangeGesture();
}

void ModulePlace::move(double side, double metres)
{
	write(pan, std::abs(side) < 0.02 ? 0.0 : juce::jlimit(-1.0, 1.0, side));
	if (instrument::input::external(module) || ui.state.getRawParameterValue(instrument::ROOM_KEY_ID)->load() < 0.5f)
		write(distance, juce::jlimit(CLOSEST, instrument::ROOM_SOURCE_DISTANCE_MAX, metres));
}

void ModulePlace::reset()
{
	const auto &rests = ui.processor.knobRests();
	begin();
	move(rests.of((prefix + "pan").toStdString()), rests.of((prefix + "distance").toStdString()));
	end();
}

void ModulePlace::end()
{
	pan.endChangeGesture();
	distance.endChangeGesture();
	ui.processor.edits().endSound();
}

void ModulePlace::learn(bool away, juce::Component *target) const
{
	if (ui.learn)
		ui.learn(prefix + (away ? "distance" : "pan"), target);
}

juce::String ModulePlace::text() const
{
	return ui.processor.inputNames().label(module) + ", " + juce::String(metres(), 2) + " m. Drag: pan and distance. Double-click: the place it has in the preset. Right-click: MIDI Learn (pan; distance with Shift).";
}
