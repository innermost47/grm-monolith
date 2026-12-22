// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureCircle.h"
#include <cmath>
#include "../core/ParameterRegistry.h"
#include "../models/LfoParams.hpp"
#include "../models/ui.hpp"
#include "../style/BrushStroke.h"
#include "ModuleCircle.h"
#include "ModuleTabs.h"

namespace { constexpr int CAPTION = 44, WRITTEN = 230; constexpr float SIDE = 0.46f; } // of the height, each module

GestureCircle::GestureCircle(UiContext &context) : ui(context), captions(static_cast<std::size_t>(instrument::NUM_MODULES))
{
	setName("Gesture circle");
	for (int a = 0; a < instrument::NUM_MODULES; ++a)
	{
		halos.push_back(std::make_unique<HaloView>(ui, a));
		halos.back()->onClick = [this, a] { ui.view.module.store(a); };
		addAndMakeVisible(*halos.back());
		for (int b = a + 1; b < instrument::NUM_MODULES; ++b)
			ribbons.push_back({a, b, ui.state.getParameter(instrument::ParameterRegistry::couplingId(a, b))});
	}
	ui.frames.add(this);
}

GestureCircle::~GestureCircle() { ui.frames.remove(this); }

juce::Point<float> GestureCircle::centreOf(int module) const
{
	const float tall = SIDE * static_cast<float>(getHeight());
	return ModuleCircle::place(getLocalBounds().toFloat().reduced(0.55f * tall, 0.5f * tall).withTrimmedBottom(8.0f), module);
}

void GestureCircle::resized()
{
	const float tall = SIDE * static_cast<float>(getHeight());
	for (int m = 0; m < static_cast<int>(halos.size()); ++m)
		halos[static_cast<std::size_t>(m)]->setBounds(juce::Rectangle<float>(tall, tall - CAPTION).withCentre(centreOf(m).translated(0.0f, -0.5f * CAPTION)).toNearestInt());
}

void GestureCircle::frame(double)
{
	if (!isShowing())
		return;
	bool changed = std::exchange(selected, ui.view.module.load()) != ui.view.module.load();
	for (auto &ribbon : ribbons)
		changed |= std::exchange(ribbon.shown, ribbon.parameter->getValue()) != ribbon.parameter->getValue();
	for (int m = 0; m < static_cast<int>(captions.size()); ++m)
	{
		int moving = 0;
		for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
			moving += ui.gestures.settings(m, s).target != instrument::LfoNone ? 1 : 0;
		const auto text = ModuleTabs::instrumentOf(ui.state, m) + ", " + (moving == 0 ? juce::String("no gesture") : juce::String(moving) + (moving > 1 ? " gestures" : " gesture"));
		changed |= std::exchange(captions[static_cast<std::size_t>(m)], text) != text;
	}
	if (changed)
		repaint();
}

void GestureCircle::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	for (const auto &ribbon : ribbons)
	{
		const float value = ribbon.parameter->getValue();
		const auto a = centreOf(ribbon.from), b = centreOf(ribbon.to), way = b - a;
		const juce::Point<float> beside(-way.y, way.x);
		std::vector<juce::Point<float>> points;
		constexpr int COUNT = 40;
		for (int i = 0; i <= COUNT; ++i) // one turns into the other
		{
			const float u = static_cast<float>(i) / COUNT;
			points.push_back(a + way * u + beside * (0.16f * std::sin(juce::MathConstants<float>::twoPi * u)));
		}
		g.setGradientFill(juce::ColourGradient(ui::moduleColour(ribbon.from).withAlpha(0.25f + 0.65f * value), a, ui::moduleColour(ribbon.to).withAlpha(0.25f + 0.65f * value), b, false));
		g.fillPath(BrushStroke::along(points, 2.0f + 40.0f * value));
	}
	for (int m = 0; m < static_cast<int>(halos.size()); ++m)
	{
		const auto place = halos[static_cast<std::size_t>(m)]->getBounds();
		const auto text = place.withY(place.getBottom()).withHeight(CAPTION).withSizeKeepingCentre(WRITTEN, CAPTION);
		if (m == selected)
		{
			g.setColour(ui::moduleWell(m));
			g.fillRoundedRectangle(text.toFloat(), 14.0f);
		}
		g.setColour(ui::moduleInk(m));
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(instrument::MODULE_NAMES[m], text.withHeight(CAPTION / 2), juce::Justification::centredBottom);
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.setColour(juce::Colour(ui::palette().warmWhite));
		g.drawText(captions[static_cast<std::size_t>(m)], text.withTrimmedTop(CAPTION / 2), juce::Justification::centredTop);
	}
}
