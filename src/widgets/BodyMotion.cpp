// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BodyMotion.h"
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/BodyConstants.hpp"
#include "../core/ModulePower.hpp"
#include "../core/MouthConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/TarabConstants.hpp"
#include "../light/Halo.h"
#include "../models/ExciterType.hpp"
#include "../models/ui.hpp"

namespace
{
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float FLOOR_DB = -54.0f, SETTLES = 5.0f; // 1/s, how fast the drawing calms down
	constexpr float STILL = 0.004f;
	constexpr float EMPTY_LUNGS = 0.8f; // of the radius of a halo
}

BodyMotion::BodyMotion(UiContext &context, int m) : ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), figure(context, m) { read(); }

const instrument::light::LightBoard::Module &BodyMotion::light() const { return ui.light[module]; }

float BodyMotion::share(const char *suffix) const
{
	const auto *parameter = ui.state.getParameter(prefix + suffix);
	return juce::jlimit(0.0f, 1.0f, parameter->getValue() + ui.gestures.amount(prefix + suffix).value_or(0.0f));
}

void BodyMotion::read()
{
	const auto choice = [this](const char *suffix) { return ui.state.getRawParameterValue(prefix + suffix)->load(); };
	now.geom = instrument::power::soundingBody(choice(instrument::power::ID), juce::roundToInt(choice("geom")));
	now.material = juce::roundToInt(choice("material"));
	now.size = share("size");
	now.thickness = share("thickness");
	now.tension = share("tension");
	now.shape = share("shape");
	now.strike = share("pos");
	now.listen = share("pickup");
	for (std::size_t i = 0; i < now.organs.size(); ++i)
		now.organs[i] = share(instrument::mouth::ORGANS[i].id);
	now.struck = instrument::isImpulsive(juce::roundToInt(choice("exciter")));
	now.colour = ui::moduleColour(module);
	readTable();
}

void BodyMotion::readTable()
{
	namespace body = instrument::body;
	const auto knob = [this](const std::string &suffix) { return ui.state.getRawParameterValue(prefix + juce::String(suffix))->load(); };
	auto &table = now.table;
	figure.refresh();
	const auto &wanted = figure.design();
	const bool piano = juce::roundToInt(knob("exciter")) == instrument::ExciterStrike && knob("shape") > 0.0f;
	const bool there = now.geom == instrument::GEOM_STRING && knob("keytrack") >= 0.5f && !piano && body::known(wanted.kind);
	table.kind = there ? wanted.kind : instrument::BodyNone;
	if (!there)
	{
		figure.clear();
		return;
	}
	table.wood = wanted.wood;
	table.width = share(body::WIDTH_ID);
	table.thickness = share(body::THICKNESS_ID);
	table.arch = share(body::ARCH_ID);
	table.tension = share(body::TENSION_ID);
	table.depth = share(body::DEPTH_ID);
	table.hole = share(body::HOLE_ID);
	table.seat = share(body::SEAT_ID);
	table.bridge = share(body::BRIDGE_ID);
	table.listen = share(body::LISTEN_ID);
	table.tarab = knob(instrument::tarab::ENABLE_ID) >= 0.5f;
}

bool BodyMotion::advance(double elapsed)
{
	waited += elapsed;
	if (waited < FRAME)
		return false;
	const auto step = static_cast<float>(waited);
	now.time += waited;
	waited = 0.0;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	const float heard = juce::jlimit(0.0f, 1.0f, 1.0f - juce::Decibels::gainToDecibels(peak, FLOOR_DB) / FLOOR_DB), before = now.energy;
	now.energy = juce::jmax(heard, before * std::exp(-SETTLES * step));
	if (now.energy < STILL)
		now.energy = 0.0f;
	read();
	std::vector<float> seen{static_cast<float>(now.geom), static_cast<float>(now.material), now.size, now.thickness, now.tension, now.shape, now.strike, now.listen};
	seen.insert(seen.end(), now.organs.begin(), now.organs.end());
	const auto &table = now.table;
	seen.insert(seen.end(), {static_cast<float>(table.kind), static_cast<float>(table.wood), table.width, table.thickness, table.arch, table.tension, table.depth, table.hole,
							 table.seat, table.bridge, table.listen, table.tarab ? 1.0f : 0.0f});
	ripple.follow(figure.get(), light(), now.time);
	now.table.relief = ripple.relief();
	now.table.section = ripple.section(0.5f + 0.36f * (2.0f * table.seat - 1.0f));
	const auto lungs = ui.processor.breath(module);
	bool changed = now.energy > 0.0f || before > 0.0f || seen != shown || std::abs(lungs.air - breath) > 0.003f || lungs.inhaling != drawing;
	changed |= std::exchange(lit, instrument::light::Halo::moves(light())) || lit;
	changed |= std::exchange(solved, ui.light.solves()) != ui.light.solves();
	shown = std::move(seen);
	breath = lungs.air;
	drawing = lungs.inhaling;
	return changed;
}

void BodyMotion::paintHalo(juce::Graphics &g, juce::Point<float> centre, float radius) const
{
	const float full = breath < 0.0f ? 1.0f : EMPTY_LUNGS + (1.0f - EMPTY_LUNGS) * juce::jlimit(0.0f, 1.0f, breath);
	instrument::light::Halo(light(), now.colour).paint(g, centre, radius * full);
}
