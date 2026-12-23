// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureSlot.h"
#include "../core/ParameterRegistry.h"
#include "../models/LfoParams.hpp"
#include "GestureNames.h"
#include "GesturePicker.h"

namespace
{
	constexpr int GAP = 6, KNOB_LINE = 32;
	ParamKnob::Value placeOf(GestureSlot::Layout layout) { return layout == GestureSlot::Layout::Page ? ParamKnob::Value::Under : ParamKnob::Value::Beside; }
	juce::String prefixOf(int module, int slot) { return instrument::ParameterRegistry::lfoPrefix(instrument::ParameterRegistry::modulePrefix(module), slot); }
}

GestureSlot::GestureSlot(UiContext &context, int m, int s, Layout shown)
	: ui(context), module(m), slot(s), layout(shown), prefix(prefixOf(m, s)), wave(context, m, s), moves(prefix + instrument::gestures::TARGET_ID),
	  rate(context, prefix + "lfo_rate", ui::moduleColour(m), placeOf(shown)),
	  division(context, prefix + "lfo_sync_division", ui::moduleColour(m), placeOf(shown)),
	  depth(context, prefix + "lfo_depth", ui::moduleColour(m), placeOf(shown))
{
	moves.setTooltip("What this gesture moves");
	moves.onClick = [this] { picker = GesturePicker::open(ui, moves, module, slot); };
	rate.setText([](double hz) { return juce::String(hz, 2) + " Hz"; });
	division.setText([this](double index)
	{ return juce::String(instrument::lfoSyncDivisionLabel(juce::roundToInt(index))) + (ui.state.getRawParameterValue(prefix + instrument::LFO_TRIPLET_ID)->load() >= 0.5f ? " T" : ""); });
	depth.setText([](double share) { return juce::String(juce::roundToInt(100.0 * share)) + " %"; });
	rate.setCaption("Pace");
	division.setCaption("Pace");
	depth.setCaption("Reach");
	for (auto *part : std::initializer_list<juce::Component *>{&wave, &moves, &rate, &depth})
		addAndMakeVisible(part);
	addChildComponent(division);
	if (layout == Layout::Page)
	{
		moves.setChoice("Choose");
		list = std::make_unique<GestureMoveList>(ui, module, slot);
		list->onChange = [this] { resized(); };
		addAndMakeVisible(*list);
		tempo = std::make_unique<ParamSwitch>(ui, prefix + "lfo_sync", ui::moduleColour(module));
		tempo->setCaption("Follows the tempo");
		triplet = std::make_unique<ParamSwitch>(ui, prefix + instrument::LFO_TRIPLET_ID, ui::moduleColour(module));
		triplet->setCaption("Triplet");
		addAndMakeVisible(*tempo);
		addAndMakeVisible(*triplet);
	}
	frame(0.0);
	ui.frames.add(this);
}

GestureSlot::~GestureSlot() { ui.frames.remove(this); }

void GestureSlot::frame(double)
{
	const auto now = ui.gestures.settings(module, slot);
	if (std::exchange(aims, now.aims()) != now.aims() || synced < 0)
	{
		for (auto *knob : {&rate, &division, &depth})
			knob->setAlpha(aims ? 1.0f : 0.5f);
		repaint();
	}
	if (const int inTime = now.syncToBpm ? 1 + (now.triplet ? 1 : 0) : 0; std::exchange(synced, inTime) != inTime)
	{
		rate.setVisible(inTime == 0);
		division.setVisible(inTime != 0);
		if (triplet)
			triplet->setEnabled(inTime != 0);
		division.repaint(); // its text says when it is a triplet
	}
	if (layout == Layout::Page)
		return; // its list says what it moves
	const auto first = std::find_if(now.routes.begin(), now.routes.end(), [](const auto &route) { return route.target != instrument::LfoNone; });
	const auto more = std::count_if(now.routes.begin(), now.routes.end(), [](const auto &route) { return route.target != instrument::LfoNone; }) - 1;
	const auto &held = first != now.routes.end() ? *first : now.routes.front();
	moves.setChoice((more > 0 ? "+" + juce::String(static_cast<int>(more)) + "  " : juce::String()) + gestureNames::route(ui.modules, module, held), gestureNames::icon(ui.modules, held.module, held.target));
}

void GestureSlot::paint(juce::Graphics &g)
{
	g.setFont(juce::FontOptions(ui::Typography{}.regular, layout == Layout::Line ? juce::Font::bold : juce::Font::plain));
	if (layout == Layout::Line)
	{
		g.setColour(ui::moduleInk(module).withMultipliedAlpha(aims ? 1.0f : 0.6f));
		g.drawText(juce::String(slot + 1), 0, 0, 18, getHeight(), juce::Justification::centredLeft);
	}
	if (layout != Layout::Page)
		return;
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.drawText(aims ? "Moves" : "Moves nothing yet", moves.getBounds().withX(0).withRight(moves.getX() - GAP), juce::Justification::centredLeft);
}

void GestureSlot::resized()
{
	auto area = getLocalBounds();
	if (layout == Layout::Card)
	{
		auto values = area.removeFromBottom(KNOB_LINE);
		wave.setBounds(area.removeFromLeft(area.getWidth() * 42 / 100));
		area.removeFromLeft(GAP);
		moves.setBounds(area.reduced(0, juce::jmax(0, (area.getHeight() - 42) / 2)));
		values.reduce(4, 1);
		depth.setBounds(values.removeFromRight(values.getWidth() / 2));
		rate.setBounds(values);
	}
	else if (layout == Layout::Line)
	{
		area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(46, area.getHeight() - GAP));
		area.removeFromLeft(20);
		wave.setBounds(area.removeFromLeft(86));
		area.removeFromLeft(GAP + 2);
		auto values = area.removeFromRight(168).withSizeKeepingCentre(168, juce::jmin(KNOB_LINE, area.getHeight()));
		area.removeFromRight(GAP);
		moves.setBounds(area.withSizeKeepingCentre(area.getWidth(), juce::jmin(36, area.getHeight())));
		depth.setBounds(values.removeFromRight(values.getWidth() / 2));
		rate.setBounds(values);
	}
	else
	{
		// Squeezed, the wave goes first, then what is written under the knobs, then the switches, then the ease of the rows.
		constexpr int HEAD = 32, APART = 8, SWITCHES = 30, WAVE = 54, CHOOSE = 112;
		const int rest = HEAD + list->fullHeight() + 3 * APART + SWITCHES;
		const int spare = area.getHeight() - rest - ParamKnob::MIN_HEIGHT;
		wave.setVisible(spare >= WAVE);
		const int knobs = juce::jlimit(ParamKnob::MIN_HEIGHT, ParamKnob::WITH_VALUE, area.getHeight() - rest - (wave.isVisible() ? WAVE : 0));
		if (wave.isVisible())
		{
			wave.setBounds(area.removeFromTop(juce::jlimit(WAVE, 110, area.getHeight() - rest - knobs)));
			area.removeFromTop(APART);
		}
		moves.setBounds(area.removeFromTop(HEAD).removeFromRight(CHOOSE));
		area.removeFromTop(GAP);
		list->setBounds(area.removeFromTop(juce::jlimit(list->leastHeight(), list->fullHeight(), area.getHeight() - knobs)));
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
