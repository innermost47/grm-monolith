// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureSlot.h"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/LfoParams.hpp"

namespace
{
	constexpr int GAP = 6, KNOB_LINE = 32;
	ParamKnob::Value placeOf(GestureSlot::Layout layout) { return layout == GestureSlot::Layout::Page ? ParamKnob::Value::Under : ParamKnob::Value::Beside; }
	juce::String prefixOf(int module, int slot) { return instrument::ParameterRegistry::lfoPrefix(instrument::ParameterRegistry::modulePrefix(module), slot); }
}

GestureSlot::GestureSlot(UiContext &context, ModuleControlWatcher &watched, int m, int s, Layout shown)
	: ui(context), watcher(watched), module(m), slot(s), layout(shown), prefix(prefixOf(m, s)), wave(context, m, s), target(context, prefix + "lfo_target", ui::moduleColour(m)),
	  rate(context, prefix + "lfo_rate", ui::moduleColour(m), placeOf(shown)),
	  division(context, prefix + "lfo_sync_division", ui::moduleColour(m), placeOf(shown)),
	  depth(context, prefix + "lfo_depth", ui::moduleColour(m), placeOf(shown))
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
	rate.setText([](double hz) { return juce::String(hz, 2) + " Hz"; });
	division.setText([this](double index)
	{ return juce::String(instrument::lfoSyncDivisionLabel(juce::roundToInt(index))) + (ui.state.getRawParameterValue(prefix + instrument::LFO_TRIPLET_ID)->load() >= 0.5f ? " T" : ""); });
	depth.setText([](double share) { return juce::String(juce::roundToInt(100.0 * share)) + " %"; });
	rate.setCaption("Pace");
	division.setCaption("Pace");
	depth.setCaption("Reach");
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
	division.repaint(); // its text says when it is a triplet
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
}

void GestureSlot::resized()
{
	auto area = getLocalBounds();
	if (layout == Layout::Card)
	{
		auto values = area.removeFromBottom(KNOB_LINE);
		wave.setBounds(area.removeFromLeft(area.getWidth() * 42 / 100));
		area.removeFromLeft(GAP);
		target.setBounds(area.reduced(0, juce::jmax(0, (area.getHeight() - 42) / 2)));
		values.reduce(4, 1);
		depth.setBounds(values.removeFromRight(values.getWidth() / 2));
		rate.setBounds(values);
	}
	else if (layout == Layout::Line)
	{
		area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(46, area.getHeight()));
		area.removeFromLeft(20);
		wave.setBounds(area.removeFromLeft(86));
		area.removeFromLeft(GAP + 2);
		auto values = area.removeFromRight(168).withSizeKeepingCentre(168, juce::jmin(KNOB_LINE, area.getHeight()));
		area.removeFromRight(GAP);
		target.setBounds(area.withSizeKeepingCentre(area.getWidth(), juce::jmin(36, area.getHeight())));
		depth.setBounds(values.removeFromRight(values.getWidth() / 2));
		rate.setBounds(values);
	}
	else
	{
		// Squeezed, the wave goes first, then what is written under the knobs, then the switches.
		constexpr int TITLE = 26, LIST = 38, APART = 8, SWITCHES = 30, WAVE = 54, REST = TITLE + LIST + 2 * APART + SWITCHES;
		const int spare = area.getHeight() - REST - ParamKnob::MIN_HEIGHT;
		wave.setVisible(spare >= WAVE);
		const int knobs = spare >= WAVE ? juce::jlimit(ParamKnob::MIN_HEIGHT, ParamKnob::WITH_VALUE, area.getHeight() - REST - WAVE) : juce::jlimit(ParamKnob::MIN_HEIGHT, ParamKnob::WITH_VALUE, area.getHeight() - REST);
		if (wave.isVisible())
			wave.setBounds(area.removeFromTop(juce::jlimit(WAVE, 110, area.getHeight() - REST - knobs)));
		area.removeFromTop(TITLE);
		target.setBounds(area.removeFromTop(LIST));
		area.removeFromTop(APART);
		auto values = area.removeFromTop(knobs);
		rate.setBounds(values.removeFromLeft(values.getWidth() / 2));
		depth.setBounds(values);
		area.removeFromTop(APART);
		tempo->setVisible(area.getHeight() >= SWITCHES);
		triplet->setVisible(tempo->isVisible());
		auto switches = area.removeFromTop(SWITCHES);
		tempo->setBounds(switches.removeFromLeft(switches.getWidth() * 62 / 100));
		triplet->setBounds(switches);
	}
	division.setBounds(rate.getBounds());
}
