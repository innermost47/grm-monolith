// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureSlot.h"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/LfoParams.hpp"

namespace
{
	constexpr int GAP = 6;
	juce::String prefixOf(int module, int slot) { return instrument::ParameterRegistry::lfoPrefix(instrument::ParameterRegistry::modulePrefix(module), slot); }
}

GestureSlot::GestureSlot(UiContext &context, ModuleControlWatcher &watched, int m, int s, Layout shown)
	: ui(context), watcher(watched), module(m), slot(s), layout(shown), prefix(prefixOf(m, s)), wave(context, m, s), target(context, prefix + "lfo_target", ui::moduleColour(m)),
	  rate(context, prefix + "lfo_rate", ui::moduleColour(m), shown == Layout::Line ? juce::Justification::centredRight : shown == Layout::Page ? juce::Justification::centred : juce::Justification::centredLeft),
	  division(context, prefix + "lfo_sync_division", ui::moduleColour(m), shown == Layout::Line ? juce::Justification::centredRight : shown == Layout::Page ? juce::Justification::centred : juce::Justification::centredLeft),
	  depth(context, prefix + "lfo_depth", ui::moduleColour(m), shown == Layout::Page ? juce::Justification::centred : juce::Justification::centredRight)
{
	target.nameOf = [this](int t) -> juce::String
	{
		if (t == instrument::LfoNone)
			return "Nothing";
		if (t >= instrument::LfoRateBase)
			return "Gesture " + juce::String(1 + (t - instrument::LfoRateBase) % instrument::LFOS_PER_MODULE) + (t < instrument::LfoDepthBase ? " pace" : " reach");
		return watcher.view(instrument::ParameterRegistry::lfoTargetSuffix(t)).label;
	};
	target.iconOf = [this](int t) -> std::string
	{
		if (t == instrument::LfoNone)
			return "target-none.svg";
		return t >= instrument::LfoRateBase ? "wave-sine.svg" : ui::targetIcon(watcher.view(instrument::ParameterRegistry::lfoTargetSuffix(t)).meaning);
	};
	target.isHeard = [this](int t)
	{
		if (t == instrument::LfoNone)
			return true;
		return ui.gestures.available(module, slot, t) && (t >= instrument::LfoRateBase || watcher.view(instrument::ParameterRegistry::lfoTargetSuffix(t)).heard);
	};
	rate.textOf = [](double hz) { return juce::String(hz, 2) + " Hz"; };
	division.textOf = [this](double index)
	{ return juce::String(instrument::lfoSyncDivisionLabel(juce::roundToInt(index))) + (ui.state.getRawParameterValue(prefix + instrument::LFO_TRIPLET_ID)->load() >= 0.5f ? " T" : ""); };
	depth.textOf = [](double share) { return juce::String(juce::roundToInt(100.0 * share)) + " %"; };
	for (auto *part : std::initializer_list<juce::Component *>{&wave, &target, &rate, &depth})
		addAndMakeVisible(part);
	addChildComponent(division);
	if (layout == Layout::Page)
	{
		tempo = std::make_unique<ParamSwitch>(ui, prefix + "lfo_sync", ui::moduleColour(module));
		tempo->setCaption("Follows the tempo");
		triplet = std::make_unique<ParamSwitch>(ui, prefix + instrument::LFO_TRIPLET_ID, ui::moduleColour(module));
		triplet->setCaption("Triplet");
		addAndMakeVisible(*tempo);
		addAndMakeVisible(*triplet);
	}
	for (const auto *suffix : {"lfo_sync", "lfo_target", static_cast<const char *>(instrument::LFO_TRIPLET_ID)})
		ui.state.addParameterListener(prefix + suffix, this);
	refresh();
}

GestureSlot::~GestureSlot()
{
	cancelPendingUpdate();
	for (const auto *suffix : {"lfo_sync", "lfo_target", static_cast<const char *>(instrument::LFO_TRIPLET_ID)})
		ui.state.removeParameterListener(prefix + suffix, this);
}

void GestureSlot::refresh()
{
	const bool synced = ui.state.getRawParameterValue(prefix + "lfo_sync")->load() >= 0.5f;
	const bool moves = target.getChoice() != instrument::LfoNone;
	rate.setVisible(!synced);
	division.setVisible(synced);
	if (triplet)
		triplet->setEnabled(synced);
	rate.setAlpha(moves ? 1.0f : 0.5f);
	division.setAlpha(moves ? 1.0f : 0.5f);
	depth.setAlpha(moves ? 1.0f : 0.5f);
	target.refresh();
	division.refresh();
}

void GestureSlot::paint(juce::Graphics &g)
{
	g.setFont(juce::FontOptions(ui::Typography{}.regular, layout == Layout::Line ? juce::Font::bold : juce::Font::plain));
	if (layout == Layout::Line)
	{
		g.setColour(ui::moduleInk(module).withMultipliedAlpha(target.getChoice() == instrument::LfoNone ? 0.6f : 1.0f));
		g.drawText(juce::String(slot + 1), 0, 0, 18, getHeight(), juce::Justification::centredLeft);
	}
	if (layout != Layout::Page)
		return;
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.drawText("Moves", target.getBounds().translated(0, -22).withHeight(20), juce::Justification::centredLeft);
	g.drawText("Pace", rate.getBounds().translated(0, -20).withHeight(20), juce::Justification::centred);
	g.drawText("Reach", depth.getBounds().translated(0, -20).withHeight(20), juce::Justification::centred);
}

void GestureSlot::resized()
{
	auto area = getLocalBounds();
	if (layout == Layout::Card)
	{
		auto values = area.removeFromBottom(22);
		wave.setBounds(area.removeFromLeft(area.getWidth() * 42 / 100));
		area.removeFromLeft(GAP);
		target.setBounds(area.reduced(0, juce::jmax(0, (area.getHeight() - 42) / 2)));
		values.reduce(4, 0);
		depth.setBounds(values.removeFromRight(values.getWidth() / 2));
		rate.setBounds(values);
	}
	else if (layout == Layout::Line)
	{
		area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(46, area.getHeight()));
		area.removeFromLeft(20);
		wave.setBounds(area.removeFromLeft(86));
		area.removeFromLeft(GAP + 2);
		auto values = area.removeFromRight(76);
		area.removeFromRight(GAP);
		target.setBounds(area.withSizeKeepingCentre(area.getWidth(), juce::jmin(36, area.getHeight())));
		depth.setBounds(values.removeFromBottom(values.getHeight() / 2));
		rate.setBounds(values);
	}
	else
	{
		wave.setBounds(area.removeFromTop(juce::jlimit(54, 110, area.getHeight() - 200)));
		area.removeFromTop(26);
		target.setBounds(area.removeFromTop(38));
		area.removeFromTop(26);
		auto values = area.removeFromTop(30);
		rate.setBounds(values.removeFromLeft(values.getWidth() / 2));
		depth.setBounds(values);
		area.removeFromTop(8);
		auto switches = area.removeFromTop(30);
		tempo->setBounds(switches.removeFromLeft(switches.getWidth() * 62 / 100));
		triplet->setBounds(switches);
	}
	division.setBounds(rate.getBounds());
}
