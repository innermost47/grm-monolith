// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BreathPanel.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/VocalConstants.hpp"
#include "../core/player/BreathConstants.hpp"
#include "../core/player/Physiques.hpp"
#include "../models/ExciterType.hpp"

BreathPanel::BreathPanel(UiContext &context, ModuleControlWatcher &watched, int m)
	: ui(context), watcher(watched), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)),
	  singer(context, prefix + instrument::vocal::SINGER_ID, ui::moduleColour(m)), breathing(context, prefix + instrument::breath::PARAMETER, ui::moduleColour(m))
{
	addAndMakeVisible(singer);
	addAndMakeVisible(breathing);
	ui.frames.add(this);
	refresh();
}

BreathPanel::~BreathPanel() { ui.frames.remove(this); }

void BreathPanel::refresh()
{
	const int e = watcher.exciter();
	const bool sings = e == instrument::ExciterVoice;
	blows = !watcher.bodyOff() && (sings || e == instrument::ExciterLips || e == instrument::ExciterReed || e == instrument::ExciterBlow);
	singer.setVisible(blows && sings);
	breathing.setVisible(blows);
	resized();
	repaint();
}

void BreathPanel::frame(double)
{
	if (!isShowing())
		return;
	const auto now = ui.processor.breath(module);
	if (std::abs(now.air - air) < 0.003f && now.inhaling == inhaling)
		return;
	air = now.air;
	inhaling = now.inhaling;
	repaint();
}

void BreathPanel::resized()
{
	auto area = getLocalBounds();
	area.removeFromTop(24);
	breathing.setBounds(area.removeFromTop(38));
	if (singer.isVisible())
	{
		area.removeFromTop(28);
		singer.setBounds(area.removeFromTop(38));
	}
}

void BreathPanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	if (!blows)
	{
		g.drawFittedText("Nobody blows here: this body is struck, plucked, bowed or shaken.", getLocalBounds().withHeight(50), juce::Justification::topLeft, 3);
		return;
	}
	g.drawText("Breath", 0, 0, getWidth(), 22, juce::Justification::centredLeft);
	if (singer.isVisible())
		g.drawText("Singer", singer.getBounds().translated(0, -24).withHeight(22), juce::Justification::centredLeft);
	const int top = (singer.isVisible() ? singer : breathing).getBottom() + 18;
	const auto state = air < 0.0f ? juce::String("At rest") : juce::String(inhaling ? "Breathing in" : "Blowing") + ", " + juce::String(juce::roundToInt(100.0f * air)) + " % of the lungs";
	g.setColour(juce::Colour(p.warmWhite));
	g.drawText(state, 0, top, getWidth(), 22, juce::Justification::centredLeft);
	const auto bar = juce::Rectangle<int>(0, top + 28, getWidth(), 18).toFloat();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(bar, 9.0f);
	if (air > 0.0f)
	{
		g.setColour(inhaling ? juce::Colour(p.warmWhite) : ui::moduleColour(module));
		g.fillRoundedRectangle(bar.withWidth(juce::jmax(18.0f, bar.getWidth() * juce::jmin(1.0f, air))), 9.0f);
	}
}
