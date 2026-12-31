// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/BodyMotion.h"
#include <cmath>
#include "PluginProcessor.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ModulePower.hpp"
#include "core/winds/MouthConstants.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "light/WellLight.h"
#include "models/bodies/ExciterType.hpp"
#include "models/window/ui.hpp"
#include "widgets/bodies/Swing.h"

namespace
{
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float EMPTY_LUNGS = 0.8f; // of the radius of a disc
}

BodyMotion::BodyMotion(UiContext &context, int m, Asleep asleep) : ui(context), module(m), always(asleep == Asleep::Shown), prefix(instrument::ParameterRegistry::modulePrefix(m)), figure(context, m), strings(context, m) { read(); }

const instrument::light::LightBoard::Module &BodyMotion::light() const { return ui.light[module]; }

float BodyMotion::share(const char *suffix) const
{
	const auto *parameter = ui.state.getParameter(prefix + suffix);
	return juce::jlimit(0.0f, 1.0f, parameter->getValue() + ui.gestures.amount(prefix + suffix).value_or(0.0f));
}

void BodyMotion::read()
{
	const auto choice = [this](const char *suffix) { return ui.state.getRawParameterValue(prefix + suffix)->load(); };
	now.geom = instrument::power::soundingBody(always ? 1.0f : choice(instrument::power::ID), juce::roundToInt(choice("geom")));
	now.material = juce::roundToInt(choice("material"));
	now.size = share("size");
	now.thickness = share("thickness");
	now.tension = share("tension");
	now.shape = share("shape");
	now.strike = share("pos");
	now.listen = share("pickup");
	for (std::size_t i = 0; i < now.organs.size(); ++i)
		now.organs[i] = share(instrument::mouth::ORGANS[i].id);
	const bool sings = juce::roundToInt(choice("exciter")) == instrument::ExciterVoice && juce::roundToInt(choice(instrument::vocal::STYLE_ID)) != instrument::vocal::Legacy;
	now.ring = sings ? share(instrument::vocal::RING_ID) : 0.0f;
	now.folds = sings ? share(instrument::vocal::FOLDS_ID) : 0.5f;
	now.singer = juce::roundToInt(choice(instrument::vocal::SINGER_ID));
	const auto mouth = ui.processor.mouth(module);
	now.strokes = mouth.strokes;
	if (mouth.sounds) // what is sung is not always what the knobs say: a high note opens the mouth
	{
		const auto &g = mouth.gesture;
		now.organs = {static_cast<float>(g.jaw), static_cast<float>(g.tongue), static_cast<float>(g.height), static_cast<float>(g.lips), static_cast<float>(g.larynx), static_cast<float>(g.velum)};
		now.ring = static_cast<float>(g.ring);
	}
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
	const bool there = now.geom == instrument::GEOM_STRING && knob("keytrack") >= 0.5f && body::known(instrument::ModuleInstrument::line(knob, body::KIND_ID, wanted.kind));
	table.kind = there ? wanted.kind : instrument::BodyNone;
	if (!there)
	{
		figure.clear();
		strings.clear();
		now.strings = {};
		return;
	}
	table.wood = wanted.wood;
	table.carrier = wanted.carrier;
	table.width = share(body::WIDTH_ID);
	table.thickness = share(body::THICKNESS_ID);
	table.arch = share(body::ARCH_ID);
	table.tension = share(body::TENSION_ID);
	table.depth = share(body::DEPTH_ID);
	table.hole = share(body::HOLE_ID);
	table.seat = share(body::SEAT_ID);
	table.bridge = share(body::BRIDGE_ID);
	table.listen = share(body::LISTEN_ID);
	relaid |= strings.refresh();
	now.strings = strings.pose();
}

bool BodyMotion::advance(double elapsed)
{
	waited += elapsed;
	if (waited < FRAME)
		return false;
	const double step = std::exchange(waited, 0.0);
	now.time += step;
	const float peak = juce::jmax(ui.processor.getModulePeakL(module), ui.processor.getModulePeakR(module));
	const float before = std::exchange(now.energy, Swing::follow(now.energy, peak, step));
	strings.advance(peak, step);
	read();
	std::vector<float> seen{static_cast<float>(now.geom), static_cast<float>(now.material), now.size, now.thickness, now.tension, now.shape, now.strike, now.listen, static_cast<float>(now.singer), now.ring, now.folds};
	seen.insert(seen.end(), now.organs.begin(), now.organs.end());
	for (const auto &stroke : now.strokes)
		seen.insert(seen.end(), {static_cast<float>(stroke.place), static_cast<float>(stroke.width), static_cast<float>(stroke.amount)});
	const auto &table = now.table;
	seen.insert(seen.end(), {static_cast<float>(table.kind), static_cast<float>(table.wood), table.width, table.thickness, table.arch, table.tension, table.depth, table.hole,
							 table.seat, table.bridge, table.listen, static_cast<float>(table.carrier)});
	ripple.follow(figure.get(), light(), now.time);
	now.table.relief = ripple.relief();
	const auto lungs = ui.processor.breath(module);
	now.inhales = lungs.inhaling;
	bool changed = std::exchange(relaid, false) || now.energy > 0.0f || before > 0.0f || seen != shown || std::abs(lungs.air - breath) > 0.003f || lungs.inhaling || lungs.inhaling != drawing || lungs.blowing != sounding;
	changed |= std::exchange(lit, instrument::light::WellLight::moves(light())) || lit;
	changed |= std::exchange(solved, ui.light.solves()) != ui.light.solves();
	shown = std::move(seen);
	breath = lungs.air;
	drawing = lungs.inhaling;
	sounding = lungs.blowing;
	return changed;
}

void BodyMotion::paintGround(juce::Graphics &g, const juce::Path &ground) const { instrument::light::WellLight(light(), ui::moduleWell(module), now.colour).paint(g, ground); }

void BodyMotion::paintDisc(juce::Graphics &g, juce::Point<float> centre, float radius) const
{
	const float full = breath < 0.0f ? 1.0f : EMPTY_LUNGS + (1.0f - EMPTY_LUNGS) * juce::jlimit(0.0f, 1.0f, breath);
	instrument::light::WellLight(light(), ui::moduleWell(module), now.colour).paintGlow(g, centre, radius * full);
}
