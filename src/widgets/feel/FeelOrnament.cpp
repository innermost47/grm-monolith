// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelOrnament.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr double EASE = 0.12; // s, to join the energy, that is told ten times a second
	constexpr double RECUT = 0.2; // s, at least, while a hand turns the body
	constexpr double STILL = 0.0005; // of a turn
	constexpr float SEEN = 0.002f;
}

FeelOrnament::FeelOrnament(UiContext &context, int its, const Cut &shape) : ui(context), feel(context.state, context.processor.getSequencerData()), cut(shape), module(its)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "ornament");
	setTooltip("The ornament of this instrument, cut by the way its own body vibrates. Its pieces wake with the energy that Feel gives its strokes, their hearts with what is stored: what will hold it once nobody plays.");
	refresh();
	ui.frames.add(this);
}

FeelOrnament::~FeelOrnament() { ui.frames.remove(this); }

void FeelOrnament::refresh()
{
	solved = ui.light.solves();
	const auto &now = ui.light[module].resting;
	since = 0.0;
	if (now == body)
		return;
	body = now;
	shape();
}

void FeelOrnament::shape()
{
	figure = instrument::light::OrnamentFigure(body, cut.mouth, cut.modes);
	stale = true;
	repaint();
}

void FeelOrnament::setCut(const Cut &other)
{
	if (cut.mouth == other.mouth && cut.modes == other.modes)
		return;
	cut = other;
	shape();
}

void FeelOrnament::turnTo(double share) { wanted = share; }

void FeelOrnament::frame(double elapsed)
{
	if (!isShowing())
		return;
	since += elapsed;
	if (solved != ui.light.solves() && since >= RECUT)
		refresh();
	const double share = 1.0 - std::exp(-elapsed / EASE);
	const auto near = [share](float from, double to) { return std::abs(static_cast<float>(to) - from) < SEEN ? static_cast<float>(to) : from + (static_cast<float>(to) - from) * static_cast<float>(share); };
	const float pieces = near(awake, feel.effort(module).value_or(0.0)), hearts = near(warm, feel.stored(module).value_or(0.0));
	const double left = std::remainder(wanted - angle, 1.0), turn = std::abs(left) < STILL ? wanted : angle + share * left;
	if (pieces == awake && hearts == warm && turn == angle)
		return;
	awake = pieces;
	warm = hearts;
	angle = turn;
	repaint();
}

void FeelOrnament::paint(juce::Graphics &g)
{
	const float now = g.getInternalContext().getPhysicalPixelScaleFactor();
	const auto cloth = Inlay::worn(ui::moduleColour(module));
	if (stale || place != getLocalBounds() || now != scale || !(cloth == made))
	{
		place = getLocalBounds();
		scale = now;
		made = cloth;
		stale = false;
		inlay.make(figure, cut, place.toFloat(), scale, made);
	}
	inlay.paint(g, awake, warm, juce::MathConstants<float>::twoPi * static_cast<float>(angle));
}
