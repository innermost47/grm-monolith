// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/WaveView.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ChoiceIconSet.hpp"
#include "style/BrushStroke.h"
#include "style/DepthInk.h"
#include "style/MenuPlace.h"
#include "widgets/shell/MenuPill.h"

namespace
{
	constexpr double TURNS = 2.0; // shown side by side
	constexpr float DOT = 8.0f;
}

WaveView::WaveView(UiContext &context, int m, int s)
	: ui(context), module(m), slot(s), id(instrument::ParameterRegistry::lfoPrefix(instrument::ParameterRegistry::modulePrefix(m), s) + "lfo_wave")
{
	setName(id);
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	setTooltip("The movement of this gesture");
	ui.frames.add(this);
}

WaveView::~WaveView() { ui.frames.remove(this); }

juce::Point<float> WaveView::at(double phase, double turns) const
{
	const auto area = getLocalBounds().toFloat().reduced(6.0f, 7.0f);
	const double value = instrument::GesturePreview::wave(shape, phase - std::floor(phase));
	return {area.getX() + area.getWidth() * static_cast<float>(turns / TURNS), area.getCentreY() - 0.5f * area.getHeight() * static_cast<float>(value) * (0.25f + 0.75f * depth)};
}

void WaveView::frame(double)
{
	if (!isShowing())
		return;
	const auto settings = ui.gestures.settings(module, slot);
	const bool aims = settings.aims();
	const auto now = static_cast<float>(ui.gestures.phase(module, slot));
	if (settings.wave != shape || std::abs(static_cast<float>(settings.depth) - depth) > 1e-3f || aims != aimed)
	{
		shape = settings.wave;
		depth = static_cast<float>(settings.depth);
		aimed = aims;
		repaint();
	}
	if (now != dot)
		for (const float one : {std::exchange(dot, now), now})
			repaint(juce::Rectangle<float>(DOT + 4.0f, DOT + 4.0f).withCentre(at(one, 0.5 * TURNS + one - 0.5)).getSmallestIntegerContainer());
}

void WaveView::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().obsidian));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.0f);
	if (shape < 0)
		return;
	std::vector<juce::Point<float>> line;
	const int points = juce::jmax(16, getWidth() / 2);
	for (int i = 0; i <= points; ++i)
		line.push_back(at(TURNS * i / points + 0.5, TURNS * i / points));
	g.setColour(ui::moduleColour(module).withMultipliedAlpha(aimed ? 1.0f : 0.45f));
	g.fillPath(BrushStroke::along(line, juce::jlimit(4.0f, 9.0f, getHeight() * 0.11f)));
	if (dot >= 0.0f && aimed)
	{
		g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(ui::depthInk(depth)));
		g.fillEllipse(juce::Rectangle<float>(DOT, DOT).withCentre(at(dot, 0.5 * TURNS + dot - 0.5)));
	}
}

void WaveView::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu())
	{
		if (ui.learn)
			ui.learn(id, this);
		return;
	}
	auto *parameter = ui.state.getParameter(id);
	const auto *icons = ui::findChoiceIconSet(id.toStdString());
	juce::PopupMenu menu;
	const auto names = parameter->getAllValueStrings();
	for (int i = 0; i < names.size(); ++i)
		menu.addItem(juce::PopupMenu::Item(names[i]).setID(i + 1).setTicked(i == shape).setImage(MenuPill::menuIcon(icons->files[static_cast<std::size_t>(i)])));
	menu.showMenuAsync(ui::choiceOptions(*this, menu), [parameter](int result)
	{
		if (result == 0)
			return;
		parameter->beginChangeGesture();
		parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(result - 1)));
		parameter->endChangeGesture();
	});
}
