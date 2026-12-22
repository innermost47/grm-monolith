// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleFace.h"
#include "../PluginProcessor.h"
#include "../core/ModuleInstrument.h"
#include "../core/ParameterRegistry.h"
#include "../models/ModuleGeom.hpp"
#include "ModuleDialogs.h"
#include "ModuleTabs.h"

namespace
{
	constexpr int GAP = 10, LEFT = 440, RIGHT = 330, PILL = 38;
}

ModuleFace::ModuleFace(UiContext &context, int m)
	: ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), watcher(context.state, prefix, [this] { refresh(); }), power(context.state, prefix, ui::moduleColour(m)),
	  settings(ui::IconId::settings, "Settings of this module: its instrument, its keys, its timing"), body(context, m), player(context, m), figure("Figure", {"Body", "Player"}),
	  geom(context, prefix + "geom", ui::moduleColour(m), instrument::GEOM_OFF + 1), material(context, prefix + "material", ui::moduleColour(m)), exciter(context, prefix + "exciter", ui::moduleColour(m)),
	  sounds(context, m), knobs(context, watcher, m), sides("Side", {"Gestures", "Breath", "Listens"}), gestures(context, watcher, m, GestureSlot::Layout::Page), breath(context, watcher, m), listens(context, m)
{
	scroller.setViewedComponent(&knobs, false);
	scroller.setScrollBarsShown(true, false);
	scroller.setScrollBarThickness(12);
	settings.setName(prefix + "settings");
	settings.onClick = [this] { ModuleDialogs::showBody(ui, module); };
	source.setName(prefix + "source");
	source.onClick = [this] { ModuleDialogs::showSource(ui, module); };
	power.addMouseListener(this, true);
	geom.onPick = [this] { power.switchOn(); };
	sides.onChoose = [this](int index) { ui.view.side.store(index); showSide(index); };
	for (auto *part : std::initializer_list<juce::Component *>{&power, &settings, &sounds, &geom, &material, &exciter, &scroller, &sides, &figure})
		addAndMakeVisible(part);
	addChildComponent(source);
	addChildComponent(body);
	addChildComponent(player);
	figure.onChoose = [this](int index)
	{
		ui.view.player.store(index == 1);
		showFigure();
	};
	figure.choose(ui.view.player.load() ? 1 : 0, false);
	showFigure();
	for (auto *part : std::initializer_list<juce::Component *>{&gestures, &breath, &listens})
		addChildComponent(part);
	sides.choose(ui.view.side.load(), false);
	showSide(ui.view.side.load());
	refresh();
}

void ModuleFace::showSide(int index)
{
	gestures.setVisible(index == static_cast<int>(instrument::FocusSide::Gestures));
	breath.setVisible(index == static_cast<int>(instrument::FocusSide::Breath));
	listens.setVisible(index == static_cast<int>(instrument::FocusSide::Listens));
}

void ModuleFace::showFigure()
{
	body.setVisible(!ui.view.player.load());
	player.setVisible(ui.view.player.load());
}

void ModuleFace::refresh()
{
	const bool off = watcher.bodyOff();
	settings.setVisible(watcher.hasStringOptions() || watcher.hasPlayOptions());
	source.setVisible(!off && ModuleDialogs::hasSource(watcher.exciter()));
	source.setButtonText(ModuleDialogs::sourceName(watcher.exciter()) + "...");
	material.setEnabled(watcher.view("material").heard);
	exciter.setEnabled(!off);
	const juce::String wanted(off ? std::string() : instrument::ModuleInstrument::suffix(geom.getChoice(), watcher.exciter(), ui.state.getRawParameterValue(prefix + "keytrack")->load() >= 0.5f));
	if (instrument == nullptr ? wanted.isNotEmpty() : instrument->getParameterId() != prefix + wanted)
	{
		instrument.reset();
		if (wanted.isNotEmpty())
		{
			instrument = std::make_unique<ParamMenu>(ui, prefix + wanted, ui::moduleColour(module));
			addAndMakeVisible(*instrument);
		}
	}
	knobs.refresh();
	gestures.refresh();
	breath.refresh();
	resized();
	repaint();
}

void ModuleFace::paint(juce::Graphics &g)
{
	for (const auto &panel : {juce::Rectangle<int>(0, 0, LEFT, getHeight()), sheet, side})
		ui::drawModuleFrame(g, panel.toFloat(), module);
	g.setColour(ui::moduleWell(module));
	g.fillRoundedRectangle(picture.toFloat(), 18.0f);
}

void ModuleFace::resized()
{
	auto area = getLocalBounds();
	auto left = area.removeFromLeft(LEFT).reduced(12);
	area.removeFromLeft(GAP);
	side = area.removeFromRight(RIGHT);
	area.removeFromRight(GAP);
	sheet = area;
	left.removeFromTop(ModuleTabs::HEIGHT + 8); // the tabs of the page
	const auto pair = [](juce::Rectangle<int> row, juce::Component &one, juce::Component *two)
	{
		if (two == nullptr)
			return one.setBounds(row);
		one.setBounds(row.removeFromLeft((row.getWidth() - 8) / 2));
		row.removeFromLeft(8);
		two->setBounds(row);
	};
	pair(left.removeFromBottom(PILL), exciter, instrument.get());
	left.removeFromBottom(6);
	pair(left.removeFromBottom(PILL), geom, &material);
	left.removeFromBottom(8);
	picture = left;
	auto top = picture.reduced(12, 10).removeFromTop(32);
	power.setBounds(top.removeFromLeft(44).withSizeKeepingCentre(44, 24));
	settings.setBounds(top.removeFromRight(32));
	top.removeFromRight(4);
	sounds.setBounds(top.removeFromRight(32));
	top.removeFromRight(6);
	source.setBounds(top.removeFromRight(72));
	figure.setBounds(top.withSizeKeepingCentre(juce::jmin(150, top.getWidth() - 12), 32));
	body.setBounds(picture.withTrimmedTop(46).reduced(4));
	player.setBounds(body.getBounds());
	scroller.setBounds(sheet.reduced(4, 8));
	const int needed = knobs.neededHeight(scroller.getWidth()), width = scroller.getWidth() - (needed > scroller.getHeight() ? scroller.getScrollBarThickness() : 0);
	knobs.setSize(width, juce::jmax(scroller.getHeight(), knobs.neededHeight(width)));
	auto inner = side.reduced(16, 12);
	sides.setBounds(inner.removeFromTop(40));
	inner.removeFromTop(12);
	gestures.setBounds(inner);
	breath.setBounds(inner);
	listens.setBounds(inner);
}

void ModuleFace::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && e.eventComponent == &power && ui.learn)
		ui.learn(power.getName(), &power);
}
